#!/usr/bin/env python3
"""Verify FPM drains active requests, recycles max_requests workers, and yields idle keepalives."""
import grp
import glob
import json
import os
import pwd
import re
import signal
import socket
import struct
import subprocess
import tempfile
import threading
import time

from fcgi_client import build


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CASES = os.path.join(ROOT, "phpcotest", "cases")


def reserve_port():
    sock = socket.socket()
    sock.bind(("127.0.0.1", 0))
    port = sock.getsockname()[1]
    sock.close()
    return port


def receive_exact(sock, length):
    data = bytearray()
    while len(data) < length:
        part = sock.recv(length - len(data))
        if not part:
            raise ConnectionError("FastCGI connection closed early")
        data.extend(part)
    return bytes(data)


def receive_stdout(sock, stderr_sink=None):
    body = bytearray()
    while True:
        header = receive_exact(sock, 8)
        _, record_type, _, content_length, padding_length, _ = struct.unpack("!BBHHBB", header)
        payload = receive_exact(sock, content_length + padding_length)
        if record_type == 6:
            body.extend(payload[:content_length])
        elif record_type == 7 and stderr_sink is not None:
            stderr_sink.extend(payload[:content_length])
        elif record_type == 3:
            return bytes(body)


def response_json(stdout):
    _, separator, payload = stdout.partition(b"\r\n\r\n")
    if not separator:
        raise AssertionError("FastCGI response did not contain an HTTP header/body separator")
    try:
        return json.loads(payload)
    except json.JSONDecodeError as error:
        raise AssertionError(f"FastCGI response body is not JSON: {stdout!r}") from error


def request_status(port, query="json&full"):
    status_client = None
    for _ in range(120):
        try:
            status_client = socket.create_connection(("127.0.0.1", port), timeout=0.1)
            break
        except OSError:
            time.sleep(0.05)
    if status_client is None:
        raise RuntimeError("FPM status listener did not start")

    script = os.path.join(CASES, "sleep.php")
    env = {
        "QUERY_STRING": query,
        "REQUEST_URI": "/fpm-status",
        "SCRIPT_NAME": "/fpm-status",
        "SERVER_PORT": str(port),
        "SCRIPT_FILENAME": script,
        "DOCUMENT_ROOT": CASES,
    }
    try:
        status_client.sendall(build(script, "json", env))
        status_client.shutdown(socket.SHUT_WR)
        status_client.settimeout(5)
        return response_json(receive_stdout(status_client))
    finally:
        status_client.close()


def wait_status(port, predicate, description, query="json&full"):
    deadline = time.monotonic() + 5
    latest = None
    while time.monotonic() < deadline:
        latest = request_status(port, query)
        if predicate(latest):
            return latest
        time.sleep(0.03)
    raise AssertionError(f"timed out waiting for {description}; last status: {latest}")


def fastcgi_record(record_type, request_id, body=b""):
    padding = (-len(body)) % 8
    header = struct.pack("!BBHHBB", 1, record_type, request_id, len(body), padding, 0)
    return header + body + b"\0" * padding


def receive_record(sock):
    header = receive_exact(sock, 8)
    _, record_type, _, content_length, padding_length, _ = struct.unpack("!BBHHBB", header)
    return record_type, receive_exact(sock, content_length + padding_length)[:content_length]


def connect_app(port, master):
    for _ in range(120):
        if master.poll() is not None:
            raise RuntimeError("php-fpm exited before accepting a test connection")
        try:
            return socket.create_connection(("127.0.0.1", port), timeout=0.1)
        except OSError:
            time.sleep(0.05)
    raise RuntimeError("FPM application listener did not accept a connection")


def process_fd_count(pid):
    return len(os.listdir(f"/proc/{pid}/fd"))


def process_memory_kb(pid):
    values = {}
    with open(f"/proc/{pid}/smaps_rollup", encoding="ascii") as stream:
        for line in stream:
            key, _, value = line.partition(":")
            if key in ("Rss", "Pss", "Shared_Clean", "Shared_Dirty", "Private_Dirty"):
                values[key] = int(value.split()[0])
    return values


def fpm_memory_kb(master_pid):
    totals = {key: 0 for key in ("Rss", "Pss", "Shared_Clean", "Shared_Dirty", "Private_Dirty")}
    for pid in [master_pid, *worker_pids(master_pid)]:
        values = process_memory_kb(pid)
        for key in totals:
            totals[key] += values.get(key, 0)
    return totals


def small_shared_mappings_kb(pid, mapping_size_kb=40):
    regions = []
    current = None
    with open(f"/proc/{pid}/smaps", encoding="ascii") as stream:
        for line in stream:
            fields = line.split()
            if len(fields) >= 5 and "-" in fields[0] and len(fields[1]) == 4:
                if current and current.get("Size") == mapping_size_kb:
                    regions.append(current)
                current = {"address": fields[0], "permissions": fields[1]}
            elif current and ":" in line:
                key, _, value = line.partition(":")
                if key in ("Size", "Rss", "Pss", "Shared_Clean", "Shared_Dirty"):
                    current[key] = int(value.split()[0])
    if current and current.get("Size") == mapping_size_kb:
        regions.append(current)
    return [region for region in regions if region["permissions"].startswith("rw") and region["permissions"].endswith("s")]


def trace_sidecar_mapping(pid, address=None):
    mappings = small_shared_mappings_kb(pid)
    if address is not None:
        matches = [mapping for mapping in mappings if mapping.get("address") == address]
    else:
        matches = [
            mapping for mapping in mappings
            if mapping.get("Rss") == 0 and mapping.get("Pss") == 0
            and mapping.get("Shared_Clean") == 0 and mapping.get("Shared_Dirty") == 0
        ]
    if len(matches) != 1:
        raise AssertionError(f"expected one trace sidecar mapping for worker {pid}, found {matches} among {mappings}")
    return matches[0]


def wait_process_fd_count(pid, expected, description):
    deadline = time.monotonic() + 3
    latest = None
    while time.monotonic() < deadline:
        latest = process_fd_count(pid)
        if latest == expected:
            return latest
        if latest > expected:
            raise AssertionError(f"fd count exceeded {description}: expected {expected}, got {latest}")
        time.sleep(0.02)
    raise AssertionError(f"timed out waiting for {description}; expected {expected}, got {latest}")


def wait_stable_fd_count(pid, description, stable_samples=5):
    deadline = time.monotonic() + 3
    previous = None
    stable = 0
    latest = None
    while time.monotonic() < deadline:
        latest = process_fd_count(pid)
        if latest == previous:
            stable += 1
            if stable >= stable_samples:
                return latest
        else:
            previous = latest
            stable = 0
        time.sleep(0.03)
    raise AssertionError(f"timed out waiting for stable fd count for {description}; last={latest}")


def wait_fd_returns_to(pid, expected, description):
    deadline = time.monotonic() + 5
    latest = None
    while time.monotonic() < deadline:
        try:
            latest = process_fd_count(pid)
        except FileNotFoundError:
            raise AssertionError(f"worker exited while checking {description}")
        if latest == expected:
            return latest
        time.sleep(0.03)
    raise AssertionError(f"timed out waiting for {description}; expected {expected}, got {latest}")


def worker_pids(master_pid, pool_name="www"):
    result = subprocess.run(
        ["ps", "-eo", "pid=,ppid=,args="],
        check=True,
        capture_output=True,
        text=True,
    )
    children = []
    expected_command = f"php-fpm: pool {pool_name}"
    for line in result.stdout.splitlines():
        fields = line.strip().split(None, 2)
        if len(fields) == 3 and int(fields[1]) == master_pid and fields[2] == expected_command:
            children.append(int(fields[0]))
    return children


def verify_cooperative_warning_build_mode(fpm, coroutine_enabled):
    account = pwd.getpwuid(os.getuid())
    group = grp.getgrgid(account.pw_gid)
    timeout_warning = "request_terminate_timeout_cooperative' has no effect because 'request_terminate_timeout' is not configured"
    build_warning = "request_terminate_timeout_cooperative' has no effect because it is only supported in coroutine-enabled FPM builds"
    with tempfile.TemporaryDirectory(prefix="phpco-fpm-cooperative-mode-") as temp_dir:
        config = os.path.join(temp_dir, "fpm.conf")
        base = (
            "[global]\n"
            "daemonize = no\n"
            "[www]\n"
            f"user = {account.pw_name}\n"
            f"group = {group.gr_name}\n"
            f"listen = 127.0.0.1:{reserve_port()}\n"
            "pm = static\n"
            "pm.max_children = 1\n"
            "request_terminate_timeout_cooperative = yes\n"
        )
        cases = (
            (base, timeout_warning if coroutine_enabled else build_warning),
            (base + "request_terminate_timeout = 1s\n", None if coroutine_enabled else build_warning),
        )
        for config_text, expected_warning in cases:
            with open(config, "w", encoding="utf-8") as stream:
                stream.write(config_text)
            result = subprocess.run(
                [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
                capture_output=True,
                text=True,
                timeout=10,
            )
            output = result.stdout + result.stderr
            if result.returncode != 0 or "request_terminate_timeout_cooperative = yes" not in output:
                raise AssertionError(f"cooperative terminate config was not accepted: {output}")
            if expected_warning and expected_warning not in output:
                raise AssertionError(f"expected cooperative terminate warning {expected_warning!r}: {output}")
            if not expected_warning and (timeout_warning in output or build_warning in output):
                raise AssertionError(f"valid coroutine cooperative terminate config emitted an inactive warning: {output}")


def verify_concurrency_config_guard(fpm):
    verify_cooperative_warning_build_mode(fpm, coroutine_enabled=True)
    account = pwd.getpwuid(os.getuid())
    group = grp.getgrgid(account.pw_gid)
    with tempfile.TemporaryDirectory(prefix="phpco-fpm-config-guard-") as temp_dir:
        config = os.path.join(temp_dir, "fpm.conf")
        config_text = (
            "[global]\n"
            "daemonize = no\n"
            "[www]\n"
            f"user = {account.pw_name}\n"
            f"group = {group.gr_name}\n"
            f"listen = 127.0.0.1:{reserve_port()}\n"
            "pm = static\n"
            "pm.max_children = 1\n"
            "pm.max_coroutines = 1001\n"
        )
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(config_text)
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode == 0 or "pm.max_coroutines must not exceed" not in output:
            raise AssertionError(f"pm.max_coroutines=1001 was not rejected as above the request slot capacity: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(config_text.replace("pm.max_coroutines = 1001", "pm.max_coroutines = 1000"))
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "pm.max_coroutines = 1000" not in output:
            raise AssertionError(f"pm.max_coroutines=1000 config was not accepted: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(config_text.replace("pm.max_coroutines = 1001", "pm.max_coroutines = 2"))
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "pm.max_coroutines = 2" not in output:
            raise AssertionError(f"pm.max_coroutines=2 config was not accepted: {output}")

        zero_config = config_text.replace("pm.max_coroutines = 1001", "pm.max_coroutines = 0")
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(zero_config)
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode == 0 or "pm.max_coroutines must be a positive value" not in output:
            raise AssertionError(f"pm.max_coroutines=0 was not rejected as invalid: {output}")

        baseline_config = config_text.replace("pm.max_coroutines = 1001", "pm.max_coroutines = 1")
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config)
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "pm.max_coroutines = 1" not in output:
            raise AssertionError(f"pm.max_coroutines=1 baseline config was not accepted: {output}")
        if "request_slowlog_trace_grace = 2s" not in output:
            raise AssertionError(f"slowlog trace grace did not default to 2s: {output}")
        if "request_terminate_timeout_grace = 2s" not in output:
            raise AssertionError(f"terminate timeout grace did not default to 2s: {output}")
        if "request_terminate_timeout_cooperative = no" not in output:
            raise AssertionError(f"cooperative terminate must be opt-in by default: {output}")
        cooperative_timeout_warning = "request_terminate_timeout_cooperative' has no effect because 'request_terminate_timeout' is not configured"
        coroutine_build_warning = "request_terminate_timeout_cooperative' has no effect because it is only supported in coroutine-enabled FPM builds"
        if cooperative_timeout_warning in output or coroutine_build_warning in output:
            raise AssertionError(f"default cooperative setting unexpectedly warned: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config + "request_terminate_timeout_cooperative = yes\n")
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "request_terminate_timeout_cooperative = yes" not in output:
            raise AssertionError(f"cooperative terminate opt-in was not accepted: {output}")
        if cooperative_timeout_warning not in output:
            raise AssertionError(f"cooperative terminate without request_terminate_timeout must warn that it is inactive: {output}")

        positive_timeout_config = baseline_config + "request_terminate_timeout = 1s\nrequest_terminate_timeout_cooperative = yes\n"
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(positive_timeout_config)
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "request_terminate_timeout_cooperative = yes" not in output:
            raise AssertionError(f"cooperative terminate with a positive timeout was not accepted: {output}")
        if cooperative_timeout_warning in output or coroutine_build_warning in output:
            raise AssertionError(f"cooperative terminate with a positive timeout emitted an inactive warning: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config + "request_terminate_timeout_grace = 0s\n")
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "request_terminate_timeout_grace = 0s" not in output:
            raise AssertionError(f"zero terminate timeout grace should be accepted: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config + "request_terminate_timeout_grace = -1s\n")
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode == 0 or "request_terminate_timeout_grace" not in output:
            raise AssertionError(f"negative terminate timeout grace was not rejected: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config + "request_slowlog_trace_grace = 0s\n")
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0 or "request_slowlog_trace_grace = 0s" not in output:
            raise AssertionError(f"zero slowlog trace grace should be accepted: {output}")

        with open(config, "w", encoding="utf-8") as stream:
            stream.write(baseline_config + "request_slowlog_trace_grace = -1s\n")
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode == 0 or "request_slowlog_trace_grace" not in output:
            raise AssertionError(f"negative slowlog trace grace was not rejected: {output}")

        valid_unit_config = baseline_config + "request_terminate_timeout = 1h\n"
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(valid_unit_config)
        result = subprocess.run(
            [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
            capture_output=True,
            text=True,
            timeout=10,
        )
        output = result.stdout + result.stderr
        if result.returncode != 0:
            raise AssertionError(f"valid hour-valued timeout was rejected: {output}")

        malformed_time_values = (
            "1xs",
            "2147483648s",
            "35791395m",
            "596524h",
            "24856d",
            "999999999999999999999999s",
        )
        for time_value in malformed_time_values:
            with open(config, "w", encoding="utf-8") as stream:
                stream.write(baseline_config + f"request_terminate_timeout = {time_value}\n")
            result = subprocess.run(
                [fpm, "-tt", "-R", "-y", config, "-c", os.devnull],
                capture_output=True,
                text=True,
                timeout=10,
            )
            output = result.stdout + result.stderr
            if result.returncode == 0 or "unable to parse value for entry 'request_terminate_timeout'" not in output:
                raise AssertionError(f"invalid or out-of-range time value {time_value!r} was not rejected by the parser: {output}")


def run_case(fpm, signal_target, max_requests=0, max_children=1, max_coroutines=1):
    port = reserve_port()
    status_port = reserve_port() if signal_target in ("scoreboard", "partial_params_sigquit", "handoff_race", "handoff_partial_stdin", "keepalive_reset", "keepalive_idle_timeout", "keepalive_rejected_listener", "multi_active_overlap", "multi_active_timeout", "multi_active_max_requests", "multi_active_sigquit", "multi_active_slowlog", "multi_active_exec_timeout", "multi_active_stopping_mailbox", "max_exec_signal_chain", "management_flood", "keepalive_application_pipeline_fairness", "cooperative_body_read", "nonkeepalive_halfopen", "initial_data_timeout", "slow_frame_timeout", "pending", "pending_sigquit", "pending_max_requests", "pending_disconnect", "pending_churn", "keyreuse", "keyreuse_snapshot", "keyed_timeout", "keyed_timeout_max_requests", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_observer_bailout", "keyed_timeout_extension_catch", "keyed_timeout_cpu", "keyed_timeout_cpu_zero", "keyed_timeout_default", "keyed_timeout_noncoroutine_optin", "keyed_timeout_finished", "keyed_timeout_fastcgi_finished", "fastcgi_finished_lifecycle", "request_cpu_status", "keyed_timeout_prebegin", "max_requests_keepalive", "keyed_slowlog", "keyed_slowlog_zero_grace", "trace_safe_point", "status_sidecar_trim", "keyed_slowlog_parallel") else None
    parallel_port = reserve_port() if signal_target == "keyed_slowlog_parallel" else None
    account = pwd.getpwuid(os.getuid())
    group = grp.getgrgid(account.pw_gid)

    with tempfile.TemporaryDirectory(prefix="phpco-fpm-sigquit-") as temp_dir:
        config = os.path.join(temp_dir, "fpm.conf")
        log_path = os.path.join(temp_dir, "fpm.log")
        slowlog_path = os.path.join(temp_dir, "slow.log")
        status_config = ""
        allowed_clients_config = "listen.allowed_clients = 127.0.0.1\n" if signal_target in ("keepalive_rejected_listener", "keepalive_idle_timeout") else ""
        timeout_grace_config = (
            "request_terminate_timeout_grace = 1s\n" if signal_target == "keyed_timeout_cpu"
            else ("request_terminate_timeout_grace = 0s\n" if signal_target == "keyed_timeout_cpu_zero"
                else ("request_terminate_timeout_grace = 2s\n" if signal_target == "cooperative_body_read" else ""))
        )
        cooperative_terminate_config = (
            "request_terminate_timeout_cooperative = yes\n"
            if signal_target in ("keyed_timeout", "keyed_timeout_max_requests", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_observer_bailout", "keyed_timeout_extension_catch", "keyed_timeout_cpu", "keyed_timeout_cpu_zero", "keyed_timeout_noncoroutine_optin", "keyed_timeout_finished", "keyed_timeout_fastcgi_finished", "cooperative_body_read", "multi_active_timeout") else ""
        )
        track_finished_config = "request_terminate_timeout_track_finished = yes\n" if signal_target in ("keyed_timeout_finished", "keyed_timeout_fastcgi_finished") else ""
        timeout_config = (
            "request_terminate_timeout = 1s\n" + timeout_grace_config + cooperative_terminate_config + track_finished_config
            if signal_target in ("keyed_timeout", "keyed_timeout_max_requests", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_observer_bailout", "keyed_timeout_extension_catch", "keyed_timeout_cpu", "keyed_timeout_cpu_zero", "keyed_timeout_default", "keyed_timeout_noncoroutine_optin", "keyed_timeout_finished", "keyed_timeout_fastcgi_finished", "keyed_timeout_prebegin", "cooperative_body_read", "multi_active_timeout") else ""
        )
        slowlog_grace = "0s" if signal_target == "keyed_slowlog_zero_grace" else "1s"
        slowlog_config = (
            f"slowlog = {slowlog_path}\nrequest_slowlog_timeout = 10s\nrequest_slowlog_trace_grace = 1s\n"
            if signal_target == "trace_safe_point" else (
                f"slowlog = {slowlog_path}\nrequest_slowlog_timeout = 1s\nrequest_slowlog_trace_grace = 1s\n"
                if signal_target == "status_sidecar_trim" else (
                    f"slowlog = {slowlog_path}\nrequest_slowlog_timeout = 1s\nrequest_slowlog_trace_grace = 1s\n"
                    if signal_target == "keyreuse_snapshot" else (
                        f"slowlog = {slowlog_path}\nrequest_slowlog_timeout = 2s\nrequest_slowlog_trace_grace = 3s\n"
                        if signal_target == "keyed_slowlog_parallel" else (
                            f"slowlog = {slowlog_path}\nrequest_slowlog_timeout = 1s\nrequest_slowlog_trace_grace = {slowlog_grace}\n"
                            if signal_target in ("keyed_slowlog", "keyed_slowlog_zero_grace", "multi_active_slowlog", "multi_active_stopping_mailbox") else ""
                        )
                    )
                )
            )
        )
        if status_port is not None:
            status_config = f"pm.status_path = /fpm-status\npm.status_listen = 127.0.0.1:{status_port}\n"
        parallel_pool_config = ""
        if parallel_port is not None:
            parallel_pool_config = (
                "[parallel]\n"
                f"user = {account.pw_name}\n"
                f"group = {group.gr_name}\n"
                f"listen = 127.0.0.1:{parallel_port}\n"
                "pm = static\n"
                "pm.max_children = 1\n"
                f"slowlog = {slowlog_path}\n"
                "request_slowlog_timeout = 2s\n"
                "request_slowlog_trace_grace = 3s\n"
                "clear_env = no\n"
            )
        zend_test_extension = None
        if signal_target in ("keyed_timeout_observer_bailout", "keyed_timeout_extension_catch"):
            php = os.path.join(os.path.dirname(os.path.dirname(fpm)), "bin", "php")
            php_info = subprocess.run([php, "-i"], capture_output=True, text=True, check=True).stdout
            extension_dir = next(
                line.split("=>", 1)[1].strip().split("=>", 1)[0].strip()
                for line in php_info.splitlines() if line.startswith("extension_dir =>")
            )
            zend_test_extension = os.path.join(extension_dir, "zend_test.so")
            if not os.path.isfile(zend_test_extension):
                raise RuntimeError(f"zend_test bailout cases require extension: {zend_test_extension}")
        diagnostic_log_level = "log_level = debug\n" if signal_target == "keyed_timeout_extension_catch" else ""
        observer_args = []
        if signal_target == "keyed_timeout_observer_bailout":
            observer_args = [
                "-d", f"extension={zend_test_extension}",
                "-d", "zend_test.observer.enabled=1",
                "-d", "zend_test.observer.observe_all=1",
                "-d", "zend_test.observer.bailout_on_shutdown_drain=1",
            ]
        with open(config, "w", encoding="utf-8") as stream:
            stream.write(
                "[global]\n"
                f"error_log = {log_path}\n"
                f"{diagnostic_log_level}"
                "daemonize = no\n"
                "process_control_timeout = 10\n"
                "[www]\n"
                f"user = {account.pw_name}\n"
                f"group = {group.gr_name}\n"
                f"listen = 127.0.0.1:{port}\n"
                f"{allowed_clients_config}"
                "pm = static\n"
                f"pm.max_children = {max_children}\n"
                f"pm.max_requests = {max_requests}\n"
                f"pm.max_coroutines = {max_coroutines}\n"
                f"{timeout_config}"
                f"{slowlog_config}"
                f"{status_config}"
                "clear_env = no\n"
                f"{parallel_pool_config}"
            )

        fpm_env = os.environ.copy()
        fpm_env.pop("PHP_FPM_TEST_DROP_REQUEST_CONTEXT_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_DUPLICATE_REQUEST_CONTEXT_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_KEEPALIVE_ACCOUNTING_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_LEGACY_BEGIN_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_LEGACY_ACCEPT_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_LEGACY_LIFECYCLE_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_REQUEST_OWNER_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_REQUEST_SLOT_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_REQUEST_TRACKER_QUERY", None)
        fpm_env.pop("PHP_FPM_TEST_REQUEST_TRACKER_ADMISSION_QUERY", None)
        if signal_target == "keepalive_accounting_failure":
            fpm_env["PHP_FPM_TEST_KEEPALIVE_ACCOUNTING_QUERY"] = "ms=5&accounting_failure=keepalive"
        elif signal_target == "legacy_begin_accounting_failure":
            fpm_env["PHP_FPM_TEST_LEGACY_BEGIN_QUERY"] = "ms=5&legacy_begin=fail"
        elif signal_target == "legacy_accept_accounting_failure":
            fpm_env["PHP_FPM_TEST_LEGACY_ACCEPT_QUERY"] = "ms=5&legacy_accept=fail"
        elif signal_target == "legacy_lifecycle_accounting_failure":
            fpm_env["PHP_FPM_TEST_LEGACY_LIFECYCLE_QUERY"] = "ms=5&legacy_lifecycle=fail"
        elif signal_target == "request_context_owner_mismatch":
            fpm_env["PHP_FPM_TEST_REQUEST_OWNER_QUERY"] = "ms=5&context_owner=fail"
        elif signal_target == "request_context_slot_mismatch":
            fpm_env["PHP_FPM_TEST_REQUEST_SLOT_QUERY"] = "ms=5&context_slot=stale"
        elif signal_target == "request_context_tracker_idle":
            fpm_env["PHP_FPM_TEST_REQUEST_TRACKER_QUERY"] = "ms=5&context_tracker=idle"
        elif signal_target == "request_context_tracker_admission":
            fpm_env["PHP_FPM_TEST_REQUEST_TRACKER_ADMISSION_QUERY"] = "ms=5&context_tracker=admission"
        elif signal_target == "request_context_admission":
            fpm_env["PHP_FPM_TEST_DROP_REQUEST_CONTEXT_QUERY"] = "ms=1800&context_admission=fail"
        elif signal_target == "request_context_duplicate":
            fpm_env["PHP_FPM_TEST_DUPLICATE_REQUEST_CONTEXT_QUERY"] = "ms=1800&context_admission=duplicate"
        with open(os.devnull, "w", encoding="utf-8") as null:
            master = subprocess.Popen(
                [fpm, *(observer_args or (["-d", f"extension={zend_test_extension}"] if signal_target == "keyed_timeout_extension_catch" else [])), "-F", "-R", "-y", config, "-c", os.devnull],
                stdout=null,
                stderr=null,
                env=fpm_env,
            )

        client = None
        extra_client = None
        try:
            for _ in range(120):
                if master.poll() is not None:
                    raise RuntimeError("php-fpm exited before accepting requests")
                try:
                    client = socket.create_connection(("127.0.0.1", port), timeout=0.1)
                    break
                except OSError:
                    time.sleep(0.05)
            if client is None:
                raise RuntimeError("php-fpm listener did not start")

            script = os.path.join(CASES, "sleep.php")
            env = {
                "QUERY_STRING": "ms=1800",
                "REQUEST_URI": "/sleep.php?ms=1800",
                "REMOTE_PORT": "12345",
                "SERVER_PORT": str(port),
                "SCRIPT_FILENAME": script,
                "DOCUMENT_ROOT": CASES,
            }
            if signal_target == "keepalive_accounting_failure":
                worker_deadline = time.monotonic() + 5
                initial_workers = worker_pids(master.pid)
                while time.monotonic() < worker_deadline and len(initial_workers) != 1:
                    time.sleep(0.03)
                    initial_workers = worker_pids(master.pid)
                if len(initial_workers) != 1:
                    raise AssertionError(f"expected one worker before keepalive accounting failure, found {initial_workers}")
                original_worker = initial_workers[0]
                query = "ms=5&accounting_failure=keepalive"
                keepalive_env = dict(env)
                keepalive_env["QUERY_STRING"] = query
                keepalive_env["REQUEST_URI"] = f"/sleep.php?{query}"
                keepalive_request = bytearray(build(script, query, keepalive_env))
                keepalive_request[10] = 1
                client.sendall(keepalive_request)
                client.settimeout(5)
                response = response_json(receive_stdout(client))
                if response.get("case") != "sleep":
                    raise AssertionError(f"keepalive accounting fixture response mismatch: {response}")

                replacement_workers = []
                replacement_deadline = time.monotonic() + 5
                while time.monotonic() < replacement_deadline:
                    replacement_workers = worker_pids(master.pid)
                    if len(replacement_workers) == 1 and replacement_workers[0] != original_worker:
                        break
                    if master.poll() is not None:
                        with open(log_path, encoding="utf-8", errors="replace") as stream:
                            error_log = stream.read()
                        raise AssertionError(f"php-fpm master exited after keepalive accounting failure: {error_log}")
                    time.sleep(0.03)
                if len(replacement_workers) != 1 or replacement_workers[0] == original_worker:
                    raise AssertionError(f"idle accounting failure did not immediately recycle its worker: original={original_worker} workers={replacement_workers}")
                client.close()
                client = None
                followup_client = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5"
                followup_env["REQUEST_URI"] = "/sleep.php?ms=5"
                try:
                    followup_client.sendall(build(script, "ms=5", followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("pid") != replacement_workers[0] or followup_response.get("case") != "sleep":
                    raise AssertionError(f"replacement worker did not serve after idle accounting failure: response={followup_response}; workers={replacement_workers}")
                return

            if signal_target in ("request_context_admission", "request_context_duplicate", "legacy_begin_accounting_failure", "legacy_accept_accounting_failure", "legacy_lifecycle_accounting_failure", "request_context_owner_mismatch", "request_context_slot_mismatch", "request_context_tracker_idle", "request_context_tracker_admission"):
                worker_deadline = time.monotonic() + 5
                initial_workers = worker_pids(master.pid)
                while time.monotonic() < worker_deadline and len(initial_workers) != 1:
                    time.sleep(0.03)
                    initial_workers = worker_pids(master.pid)
                if len(initial_workers) != 1:
                    raise AssertionError(f"expected one application worker before admission failpoint, found {initial_workers}")
                original_worker = initial_workers[0]
                if signal_target == "request_context_duplicate":
                    admission_query = "ms=1800&context_admission=duplicate"
                elif signal_target == "legacy_begin_accounting_failure":
                    admission_query = "ms=5&legacy_begin=fail"
                elif signal_target == "legacy_accept_accounting_failure":
                    admission_query = "ms=5&legacy_accept=fail"
                elif signal_target == "legacy_lifecycle_accounting_failure":
                    admission_query = "ms=5&legacy_lifecycle=fail"
                elif signal_target == "request_context_owner_mismatch":
                    admission_query = "ms=5&context_owner=fail"
                elif signal_target == "request_context_slot_mismatch":
                    admission_query = "ms=5&context_slot=stale"
                elif signal_target == "request_context_tracker_idle":
                    admission_query = "ms=5&context_tracker=idle"
                elif signal_target == "request_context_tracker_admission":
                    admission_query = "ms=5&context_tracker=admission"
                else:
                    admission_query = "ms=1800&context_admission=fail"
                env["QUERY_STRING"] = admission_query
                env["REQUEST_URI"] = f"/sleep.php?{admission_query}"
                client.sendall(build(script, admission_query, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(4)
                started = time.monotonic()
                try:
                    unexpected_response = receive_stdout(client)
                except (ConnectionError, OSError):
                    unexpected_response = None
                elapsed = time.monotonic() - started
                client.close()
                client = None
                if signal_target in ("request_context_owner_mismatch", "request_context_slot_mismatch", "request_context_tracker_idle", "request_context_tracker_admission"):
                    response_body = (unexpected_response or b"").split(b"\r\n\r\n", 1)[-1]
                    if response_body or elapsed >= 1.5:
                        raise AssertionError(f"request body ran after lifecycle owner mismatch: response={unexpected_response!r}; elapsed={elapsed:.3f}s")
                elif unexpected_response is not None or elapsed >= 1.5:
                    raise AssertionError(f"request ran or received a FastCGI response after request accounting was invalidated: response={unexpected_response!r}; elapsed={elapsed:.3f}s")

                replacement_workers = []
                replacement_deadline = time.monotonic() + 5
                while time.monotonic() < replacement_deadline:
                    replacement_workers = worker_pids(master.pid)
                    if len(replacement_workers) == 1 and replacement_workers[0] != original_worker:
                        break
                    if master.poll() is not None:
                        with open(log_path, encoding="utf-8", errors="replace") as stream:
                            error_log = stream.read()
                        raise AssertionError(f"php-fpm master exited after admission failure: {error_log}")
                    time.sleep(0.03)
                if len(replacement_workers) != 1 or replacement_workers[0] == original_worker:
                    raise AssertionError(f"invalid request context did not fail closed and replace worker: workers={replacement_workers}")

                followup_client = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5"
                followup_env["REQUEST_URI"] = "/sleep.php?ms=5"
                try:
                    followup_client.sendall(build(script, "ms=5", followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("pid") != replacement_workers[0] or followup_response.get("case") != "sleep":
                    raise AssertionError(f"replacement worker did not serve after admission failure: response={followup_response}; workers={replacement_workers}")
                return

            if signal_target == "status_sidecar_trim":
                app_workers = worker_pids(master.pid)
                if len(app_workers) != max_children:
                    raise AssertionError(f"expected {max_children} application workers before status test, found {app_workers}")
                app_mappings = {pid: trace_sidecar_mapping(pid) for pid in app_workers}
                for pid, mapping in app_mappings.items():
                    if mapping.get("Size") != 40 or mapping.get("Rss") != 0 or mapping.get("Pss") != 0:
                        raise AssertionError(f"application worker {pid} did not retain an untouched two-request-slot sidecar arena: {mapping}")

                sidecar_arena_size_kb = next(iter(app_mappings.values()))["Size"] * max_children
                status = request_status(status_port, "json&full&requests")
                if status.get("pool") != "www" or status.get("total processes") != max_children:
                    raise AssertionError(f"status child failed to read the shared application scoreboard: {status}")
                if status.get("request slot summary") != {}:
                    raise AssertionError(f"empty application slots did not produce an empty request summary: {status}")
                status_deadline = time.monotonic() + 3
                status_workers = worker_pids(master.pid, "www_status")
                while time.monotonic() < status_deadline and not status_workers:
                    time.sleep(0.03)
                    status_workers = worker_pids(master.pid, "www_status")
                if not status_workers:
                    raise AssertionError("status listener did not keep an on-demand status child alive")
                for pid in status_workers:
                    mappings = small_shared_mappings_kb(pid, sidecar_arena_size_kb)
                    if mappings:
                        raise AssertionError(f"status worker {pid} retained the full application trace arena ({sidecar_arena_size_kb}KiB): {mappings}")
                status_after = request_status(status_port, "json&full&requests")
                if status_after.get("pool") != "www" or status_after.get("total processes") != max_children:
                    raise AssertionError(f"status request failed after child-local arena unmap: {status_after}")

                trace_query = "ms=1800&generation=status-unmap&fpm_trace=loop"
                env["QUERY_STRING"] = trace_query
                env["REQUEST_URI"] = f"/sleep.php?{trace_query}"
                client.sendall(build(script, trace_query, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(8)
                trace_status = wait_status(
                    status_port,
                    lambda current: len(current.get("request slots", [])) == 1
                    and current["request slots"][0].get("query string") == trace_query
                    and current["request slots"][0].get("state") == "Running"
                    and current.get("request slot summary", {}).get(
                        str(current["request slots"][0].get("pid")), {}
                    ).get("stage counts", {}).get("Running") == 1
                    and current.get("request slot summary", {}).get(
                        str(current["request slots"][0].get("pid")), {}
                    ).get("in-flight slots") == 1,
                    "app worker running a yielding slowlog request after status arena unmap",
                    query="json&full&requests",
                )
                trace_slot = trace_status["request slots"][0]
                trace_pid, trace_key = trace_slot["pid"], trace_slot["key"]
                if trace_pid not in app_workers or not trace_key:
                    raise AssertionError(f"post-unmap slowlog request has an unexpected pid/key: {trace_slot}")
                if trace_slot.get("safe-point snapshot captured") is not False:
                    raise AssertionError(f"fresh request unexpectedly reported a captured safe-point snapshot: {trace_slot}")

                trace_header = f"pid {trace_pid} request key {trace_key} (worker safe-point snapshot)"
                trace_deadline = time.monotonic() + 5
                slowlog_text = ""
                while time.monotonic() < trace_deadline:
                    try:
                        with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                            slowlog_text = stream.read()
                    except FileNotFoundError:
                        pass
                    if trace_header in slowlog_text:
                        break
                    time.sleep(0.05)
                if trace_header not in slowlog_text:
                    with open(log_path, encoding="utf-8", errors="replace") as stream:
                        trace_error_log = stream.read()
                    if "request_slowlog_timeout' is not supported" in trace_error_log:
                        print("SKIP status-sidecar slowlog continuation: request_slowlog_timeout is unsupported on this build")
                        return
                    raise AssertionError(f"app worker could not publish slowlog snapshot after status arena unmap: key={trace_key}; slowlog={slowlog_text}; error_log={trace_error_log}")

                active_after_trace = request_status(status_port, "json&full&requests")
                active_slots = active_after_trace.get("request slots", [])
                if len(active_slots) != 1 or active_slots[0].get("pid") != trace_pid or active_slots[0].get("key") != trace_key:
                    raise AssertionError(f"slowlog snapshot was not produced while the keyed request remained active: {active_after_trace}")
                if active_slots[0].get("safe-point snapshot captured") is not True:
                    raise AssertionError(f"status did not report the matching request's captured safe-point snapshot: {active_slots[0]}")
                summary = active_after_trace.get("request slot summary", {}).get(str(trace_pid), {})
                if (summary.get("occupied slots") != 1 or summary.get("in-flight slots") != 1
                        or summary.get("stage counts", {}).get("Running") != 1):
                    raise AssertionError(f"request slot summary did not match its single Running request: {active_after_trace}")
                legacy_status = request_status(status_port, "json&full")
                if "request slots" in legacy_status or "request slot summary" in legacy_status or any(
                    "safe-point snapshot captured" in process
                    for process in legacy_status.get("processes", [])
                ):
                    raise AssertionError(f"safe-point snapshot metadata leaked into legacy full JSON status: {legacy_status}")
                mappings_with_snapshot = {
                    pid: trace_sidecar_mapping(pid, app_mappings[pid]["address"])
                    for pid in app_workers
                }
                for pid, mapping in mappings_with_snapshot.items():
                    expected_rss = mapping.get("Size") // 2 if pid == trace_pid else 0
                    if mapping.get("Rss") != expected_rss:
                        raise AssertionError(f"post-unmap snapshot faulted the wrong request slot: pid={pid}; mapping={mapping}; trace_pid={trace_pid}")

                response = response_json(receive_stdout(client))
                client.close()
                client = None
                if response.get("case") != "sleep" or response.get("pid") != trace_pid:
                    raise AssertionError(f"post-unmap slowlog request response mismatch: expected pid={trace_pid}; response={response}")
                cleaned_status = wait_status(
                    status_port,
                    lambda current: current.get("request slots") == [],
                    "post-unmap slowlog request slot cleanup",
                    query="json&full&requests",
                )
                if cleaned_status.get("request slot summary") != {}:
                    raise AssertionError(f"request slot summary was not cleared with its generation: {cleaned_status}")
                with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                    slowlog_text = stream.read()
                if slowlog_text.count(trace_header) != 1 or "sleep.php" not in slowlog_text or "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"post-unmap slowlog record was missing, duplicated, or incomplete: {slowlog_text}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    trace_error_log = stream.read()
                if "not ready after grace; falling back to ptrace" in trace_error_log:
                    raise AssertionError(f"yielding snapshot fell back to ptrace after status unmap: {trace_error_log}")
                mappings_after_cleanup = {
                    pid: trace_sidecar_mapping(pid, app_mappings[pid]["address"])
                    for pid in app_workers
                }
                for pid, mapping in mappings_after_cleanup.items():
                    if mapping.get("Rss") != 0 or mapping.get("Pss") != 0:
                        raise AssertionError(f"post-unmap snapshot pages were not reclaimed for worker {pid}: {mapping}")
                final_status = request_status(status_port, "json&full&requests")
                if final_status.get("pool") != "www" or final_status.get("total processes") != max_children:
                    raise AssertionError(f"status child could not serve after post-unmap slowlog snapshot: {final_status}")
                print(
                    f"STATUS_SIDECAR_TRIM app_workers={app_mappings} status_workers={status_workers} "
                    f"snapshot_pid={trace_pid} key={trace_key} active={mappings_with_snapshot} cleanup={mappings_after_cleanup} status=PASS",
                    flush=True,
                )
                return

            if signal_target == "trace_safe_point":
                worker_deadline = time.monotonic() + 5
                app_workers = worker_pids(master.pid)
                while time.monotonic() < worker_deadline and len(app_workers) < max_children:
                    time.sleep(0.05)
                    app_workers = worker_pids(master.pid)
                if len(app_workers) != max_children:
                    raise AssertionError(f"expected {max_children} static application workers, found {app_workers}")

                control_query = "ms=1600"
                env["QUERY_STRING"] = control_query
                env["REQUEST_URI"] = f"/sleep.php?{control_query}"
                client.sendall(build(script, control_query, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                control_status = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("state") == "Running",
                    "control request running for trace memory probe",
                    query="json&full&requests",
                )
                control_worker_pid = control_status["request slots"][0]["pid"]
                if control_worker_pid not in app_workers:
                    raise AssertionError(f"control request ran outside the expected application workers: {control_worker_pid} not in {app_workers}")
                time.sleep(0.15)
                memory_control = fpm_memory_kb(master.pid)
                control_response = response_json(receive_stdout(client))
                if control_response.get("ms") != 1600:
                    raise AssertionError(f"trace memory control request failed: {control_response}")
                client.close()
                mappings_control = {pid: trace_sidecar_mapping(pid) for pid in app_workers}
                for pid, mapping in mappings_control.items():
                    if mapping.get("Size") != 40 or mapping.get("Rss") != 0 or mapping.get("Pss") != 0:
                        raise AssertionError(f"worker {pid} did not retain an untouched 40KiB request-slot trace arena: {mapping}")
                client = connect_app(port, master)

                trace_query = "ms=1600&fpm_trace=1"
                env["QUERY_STRING"] = trace_query
                env["REQUEST_URI"] = f"/sleep.php?{trace_query}"
                client.sendall(build(script, trace_query, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                active_status = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("state") == "Running",
                    "request running while exercising a Zend VM trace safe point",
                    query="json&full&requests",
                )
                active_slot = active_status["request slots"][0]
                worker_pid = active_slot["pid"]
                if worker_pid not in app_workers:
                    raise AssertionError(f"trace request ran outside the expected application workers: {worker_pid} not in {app_workers}")
                time.sleep(0.15)
                memory_trace = fpm_memory_kb(master.pid)
                mappings_trace = {
                    pid: trace_sidecar_mapping(pid, mappings_control[pid]["address"])
                    for pid in app_workers
                }
                fastcgi_stderr = bytearray()
                response = response_json(receive_stdout(client, fastcgi_stderr))
                memory_after = fpm_memory_kb(master.pid)
                mappings_after = {
                    pid: trace_sidecar_mapping(pid, mappings_control[pid]["address"])
                    for pid in app_workers
                }
                if response.get("ms") != 1600:
                    raise AssertionError(f"safe-point trace test request failed: {response}")
                for pid in app_workers:
                    active_mapping = mappings_trace[pid]
                    cleaned_mapping = mappings_after[pid]
                    expected_rss = active_mapping["Size"] // 2 if pid == worker_pid else 0
                    if active_mapping.get("Rss") != expected_rss:
                        raise AssertionError(f"worker {pid} has unexpected per-request snapshot RSS: {active_mapping}")
                    if cleaned_mapping.get("Rss") != 0 or cleaned_mapping.get("Pss") != 0:
                        raise AssertionError(f"worker {pid} request-slot snapshot pages not reclaimed: {cleaned_mapping}")
                trace_output = fastcgi_stderr.decode("utf-8", errors="replace")
                trace_line = next((line for line in trace_output.splitlines() if "FPM_TRACE_SAFEPOINT key=" in line), None)
                if not trace_line or "frames=" not in trace_line or "file=" not in trace_line or "sleep.php" not in trace_line:
                    raise AssertionError(f"real request did not capture a keyed VM safe-point snapshot: slot={active_slot}; trace={trace_line}; stderr={trace_output}")
                print(
                    "TRACE_SNAPSHOT_MEMORY_KB "
                    f"control_active={memory_control} trace_active={memory_trace} after_cleanup={memory_after} "
                    f"worker_sidecars_control={mappings_control} trace={mappings_trace} cleanup={mappings_after}",
                    flush=True,
                )
                client.close()
                client = None
                return

            if signal_target == "keyed_slowlog_parallel":
                www_workers = worker_pids(master.pid, "www")
                parallel_workers = worker_pids(master.pid, "parallel")
                worker_deadline = time.monotonic() + 5
                while time.monotonic() < worker_deadline and (len(www_workers) != 1 or len(parallel_workers) != 1):
                    time.sleep(0.05)
                    www_workers = worker_pids(master.pid, "www")
                    parallel_workers = worker_pids(master.pid, "parallel")
                if len(www_workers) != 1 or len(parallel_workers) != 1 or www_workers[0] == parallel_workers[0]:
                    raise AssertionError(f"expected separate workers for the two slowlog pools: www={www_workers}; parallel={parallel_workers}")

                extra_client = connect_app(parallel_port, master)
                slowlog_requests = [
                    {"client": client, "marker": "alpha", "pool": "www", "query": "ms=1800&generation=parallel-alpha&fpm_trace=parallel-alpha", "status_port": status_port, "pid": www_workers[0]},
                    {"client": extra_client, "marker": "beta", "pool": "parallel", "query": "ms=1800&generation=parallel-beta&fpm_trace=parallel-beta", "pid": parallel_workers[0]},
                ]
                for request in slowlog_requests:
                    request_env = dict(env)
                    request_env["QUERY_STRING"] = request["query"]
                    request_env["REQUEST_URI"] = f"/sleep.php?{request['query']}"
                    keepalive_request = bytearray(build(script, request["query"], request_env))
                    keepalive_request[10] = 1
                    request["client"].sendall(keepalive_request)
                    request["client"].settimeout(12)

                alpha_active = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("query string") == slowlog_requests[0]["query"]
                    and status["request slots"][0].get("pid") == www_workers[0]
                    and status["request slots"][0].get("state") == "Running",
                    "www worker running the alpha slowlog request",
                    query="json&full&requests",
                )
                slowlog_requests[0]["key"] = alpha_active["request slots"][0]["key"]
                if not slowlog_requests[0]["key"]:
                    raise AssertionError(f"alpha slowlog request did not receive a key: {alpha_active}")
                expected_keys = {
                    (slowlog_requests[0]["pid"], slowlog_requests[0]["key"]): ("alpha", "www")
                }
                beta_header = f"[pool parallel] pid {parallel_workers[0]} request key "
                overlap_deadline = time.monotonic() + 5
                slowlog_text = ""
                while time.monotonic() < overlap_deadline:
                    try:
                        with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                            slowlog_text = stream.read()
                    except FileNotFoundError:
                        pass
                    if beta_header in slowlog_text:
                        current_alpha = request_status(status_port, "json&full&requests")
                        alpha_slots = current_alpha.get("request slots", [])
                        if len(alpha_slots) != 1 or alpha_slots[0].get("pid") != www_workers[0] or alpha_slots[0].get("key") != slowlog_requests[0]["key"]:
                            raise AssertionError(f"alpha worker stopped before beta worker reached slowlog safe point: status={current_alpha}; slowlog={slowlog_text}")
                        break
                    time.sleep(0.05)
                if beta_header not in slowlog_text:
                    with open(log_path, encoding="utf-8", errors="replace") as stream:
                        parallel_error_log = stream.read()
                    if "request_slowlog_timeout' is not supported" in parallel_error_log:
                        print("SKIP parallel keyed slowlog test: request_slowlog_timeout is unsupported on this build")
                        return
                    raise AssertionError(f"beta worker produced no slowlog snapshot while alpha was expected active: {slowlog_text}; error_log={parallel_error_log}")
                beta_match = re.search(r"\[pool parallel\] pid (\d+) request key (\d+) \(worker safe-point snapshot\)", slowlog_text)
                if not beta_match or int(beta_match.group(1)) != parallel_workers[0]:
                    raise AssertionError(f"parallel pool slowlog header did not match its worker: {slowlog_text}")
                beta_pair = (int(beta_match.group(1)), int(beta_match.group(2)))
                expected_keys[beta_pair] = ("beta", "parallel")
                for request in slowlog_requests:
                    response = response_json(receive_stdout(request["client"]))
                    request["client"].close()
                    if response.get("case") != "sleep" or response.get("pid") != request["pid"]:
                        raise AssertionError(f"parallel slowlog FastCGI response was mismatched: request={request}; response={response}")
                client = None
                extra_client = None

                deadline = time.monotonic() + 5
                slowlog_text = ""
                while time.monotonic() < deadline:
                    try:
                        with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                            slowlog_text = stream.read()
                    except FileNotFoundError:
                        pass
                    if all(f"pid {pid} request key {key} (worker safe-point snapshot)" in slowlog_text
                        for pid, key in expected_keys):
                        break
                    time.sleep(0.05)

                header_pattern = re.compile(
                    r"(?m)^.*\[pool (www|parallel)\] pid (\d+) request key (\d+) \(worker safe-point snapshot\)$"
                )
                headers = list(header_pattern.finditer(slowlog_text))
                observed_pairs = [(int(match.group(2)), int(match.group(3))) for match in headers]
                if len(headers) != 2 or set(observed_pairs) != set(expected_keys):
                    raise AssertionError(f"parallel safe-point snapshot headers were missing, duplicated, or mis-keyed: expected={expected_keys}; observed={observed_pairs}; slowlog={slowlog_text}")
                for index, header in enumerate(headers):
                    block_end = headers[index + 1].start() if index + 1 < len(headers) else len(slowlog_text)
                    block = slowlog_text[header.start():block_end]
                    pair = (int(header.group(2)), int(header.group(3)))
                    expected_marker, expected_pool = expected_keys[pair]
                    expected_stack_marker = f"fpm_parallel_slowlog_{expected_marker}"
                    if header.group(1) != expected_pool or expected_stack_marker not in block:
                        raise AssertionError(f"worker snapshot stack was attributed to the wrong worker/pool/request: pair={pair}; expected_pool={expected_pool}; marker={expected_stack_marker}; block={block}")
                if "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"parallel yielding requests unexpectedly used a failed ptrace dump: {slowlog_text}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    error_log = stream.read()
                if "not ready after grace; falling back to ptrace" in error_log:
                    raise AssertionError(f"yielding workers missed their safe-point snapshot grace: {error_log}")
                return

            if signal_target in ("keyed_slowlog", "keyed_slowlog_zero_grace"):
                request_keys = []
                request_count = 1 if signal_target == "keyed_slowlog_zero_grace" else 2
                for index in range(request_count):
                    trace_mode = "spin" if signal_target == "keyed_slowlog_zero_grace" else ("loop" if index == 0 else "spin")
                    trace_parameter = f"&fpm_trace={trace_mode}"
                    query_string = f"ms=1800&generation={index}{trace_parameter}"
                    env["QUERY_STRING"] = query_string
                    env["REQUEST_URI"] = f"/sleep.php?{query_string}"
                    keepalive_request = bytearray(build(script, query_string, env))
                    keepalive_request[10] = 1
                    client.sendall(keepalive_request)
                    client.settimeout(8)
                    running = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 1
                        and status["request slots"][0].get("state") == "Running",
                        f"slowlog generation {index} running",
                        query="json&full&requests",
                    )
                    slot = running["request slots"][0]
                    if slot.get("query string") != query_string:
                        raise AssertionError(f"slowlog generation slot mismatch: {slot}")
                    request_keys.append(slot["key"])
                    if index == 0:
                        trace_pid = slot["pid"]
                    response = response_json(receive_stdout(client))
                    if response.get("ms") != 1800:
                        raise AssertionError(f"slowlog keepalive response failed: {response}")
                    wait_status(
                        status_port,
                        lambda status: status.get("request slots") == [],
                        f"slowlog generation {index} slot cleanup",
                        query="json&full&requests",
                    )

                if len(request_keys) == 2 and request_keys[1] <= request_keys[0]:
                    raise AssertionError(f"slowlog request keys did not advance on keepalive reuse: {request_keys}")
                deadline = time.monotonic() + 4
                slowlog_text = ""
                while time.monotonic() < deadline:
                    try:
                        with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                            slowlog_text = stream.read()
                    except FileNotFoundError:
                        pass
                    if all(f"pid {trace_pid} request key {key}" in slowlog_text for key in request_keys):
                        break
                    time.sleep(0.05)
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    error_log = stream.read()
                if "request_slowlog_timeout' is not supported" in error_log:
                    print("SKIP keyed slowlog test: request_slowlog_timeout is unsupported on this build")
                    return
                if "not ready after grace; falling back to ptrace" not in error_log:
                    raise AssertionError(f"configured slowlog trace grace did not trigger ptrace fallback: {error_log}")
                missing_trace_keys = [key for key in request_keys if slowlog_text.count(f"pid {trace_pid} request key {key}") != 1]
                if missing_trace_keys:
                    raise AssertionError(f"slowlog trace headers were missing or duplicated for keys {missing_trace_keys}: {slowlog_text}")
                expected_snapshots = 0 if signal_target == "keyed_slowlog_zero_grace" else 1
                if slowlog_text.count("(worker safe-point snapshot)") != expected_snapshots or "sleep.php" not in slowlog_text:
                    raise AssertionError(f"slowlog used an unexpected number of worker snapshots: expected={expected_snapshots}; slowlog={slowlog_text}")
                if "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"CPU-bound ptrace fallback did not produce a stack trace: {slowlog_text}; error_log={error_log}")
                client.close()
                client = None
                return

            if signal_target in ("keyed_timeout_fastcgi_finished", "fastcgi_finished_lifecycle"):
                previous_workers = worker_pids(master.pid)
                if len(previous_workers) != 1:
                    raise RuntimeError(f"expected one worker before fastcgi_finish_request timeout test, found {previous_workers}")
                worker_pid = previous_workers[0]
                query_string = "ms=5&fpm_trace=fastcgi-finished"
                env["QUERY_STRING"] = query_string
                env["REQUEST_URI"] = f"/sleep.php?{query_string}"
                client.sendall(build(script, query_string, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                response = response_json(receive_stdout(client))
                if response.get("case") != "fastcgi-finished" or response.get("pid") != worker_pid:
                    raise AssertionError(f"fastcgi_finish_request response mismatch: {response}; expected pid={worker_pid}")
                continuation_status = wait_status(
                    status_port,
                    lambda current: any(
                        slot.get("pid") == worker_pid and slot.get("query string") == query_string
                        and slot.get("state") == "Ending"
                        for slot in current.get("request slots", [])
                    ),
                    "PHP continuation retains its keyed slot after fastcgi_finish_request",
                    query="json&full&requests",
                )
                continuation_summary = continuation_status.get("request slot summary", {}).get(str(worker_pid), {})
                if (continuation_summary.get("occupied slots") != 1
                        or continuation_summary.get("in-flight slots") != 1
                        or continuation_summary.get("stage counts", {}).get("Ending") != 1):
                    raise AssertionError(f"PHP continuation was not counted in-flight after response close: {continuation_status}")
                client.close()
                client = None
                if signal_target == "fastcgi_finished_lifecycle":
                    completed_status = wait_status(
                        status_port,
                        lambda current: current.get("request slots") == [],
                        "PHP continuation completion clears its keyed request slot",
                        query="json&full&requests",
                    )
                    if completed_status.get("request slot summary") != {}:
                        raise AssertionError(f"completed fastcgi_finish_request lifecycle left a summary: {completed_status}")
                    if worker_pid not in worker_pids(master.pid):
                        raise AssertionError("normal fastcgi_finish_request continuation unexpectedly recycled its worker")
                    return
                deadline = time.monotonic() + 6
                remaining_workers = worker_pids(master.pid)
                while time.monotonic() < deadline and worker_pid in remaining_workers:
                    if master.poll() is not None:
                        raise AssertionError("FPM master exited after track_finished timeout")
                    time.sleep(0.05)
                    remaining_workers = worker_pids(master.pid)
                if worker_pid in remaining_workers:
                    raise AssertionError(f"track_finished timeout did not recycle worker {worker_pid}: {remaining_workers}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    timeout_log = stream.read()
                if "execution timed out" not in timeout_log or query_string not in timeout_log:
                    raise AssertionError(f"fastcgi_finish_request continuation was not timed out: {timeout_log}")
                if "requesting cooperative termination" in timeout_log:
                    raise AssertionError(f"Finished-stage timeout unexpectedly entered cooperative terminate: {timeout_log}")
                if "FPM_FASTCGI_FINISHED_CONTINUATION_DONE" in timeout_log:
                    raise AssertionError("track_finished timeout allowed the shutdown continuation to complete")
                return

            if signal_target == "keyed_timeout_prebegin":
                previous_workers = worker_pids(master.pid)
                if len(previous_workers) != 1:
                    raise RuntimeError(f"expected one worker before pre-BEGIN timeout test, found {previous_workers}")
                previous_pid = previous_workers[0]
                waiting = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 0
                    and status.get("processes", [{}])[0].get("state") == "Reading headers",
                    "accepted connection before BEGIN_REQUEST timeout",
                    query="json&full&requests",
                )
                if waiting.get("request slots") != []:
                    raise AssertionError(f"connection without BEGIN_REQUEST unexpectedly allocated a request slot: {waiting}")
                deadline = time.monotonic() + 6
                replacement_pids = []
                while time.monotonic() < deadline:
                    if master.poll() is not None:
                        raise AssertionError("FPM master exited during pre-BEGIN terminate timeout")
                    replacement_pids = worker_pids(master.pid)
                    if replacement_pids and previous_pid not in replacement_pids:
                        break
                    time.sleep(0.05)
                if not replacement_pids or previous_pid in replacement_pids:
                    raise AssertionError(f"legacy pre-BEGIN timeout fallback did not recycle worker: {replacement_pids}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    timeout_log = stream.read()
                if "execution timed out" not in timeout_log:
                    raise AssertionError(f"pre-BEGIN connection was not handled by legacy timeout fallback: {timeout_log}")
                return

            if signal_target == "cooperative_body_read":
                workers = worker_pids(master.pid)
                if len(workers) != 1:
                    raise RuntimeError(f"expected one worker before cooperative body-read timeout, found {workers}")
                query_string = "fpm_trace=body-read"
                post_env = dict(env)
                post_env["QUERY_STRING"] = query_string
                post_env["REQUEST_URI"] = f"/sleep.php?{query_string}"
                post_env["REQUEST_METHOD"] = "PUT"
                post_env["CONTENT_LENGTH"] = "8"
                post_env["CONTENT_TYPE"] = "application/octet-stream"
                partial_request = build(script, query_string, post_env)
                partial_request = partial_request[:-8] + struct.pack("!BBHHBB", 1, 5, 1, 8, 0, 0) + b"ab"
                client.sendall(partial_request)
                try:
                    running = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 1
                        and status["request slots"][0].get("state") == "Running"
                        and status["request slots"][0].get("query string") == query_string,
                        "PHP script blocked reading an incomplete FastCGI body",
                        query="json&full&requests",
                    )
                except AssertionError as error:
                    with open(log_path, encoding="utf-8", errors="replace") as stream:
                        raise AssertionError(f"{error}; FPM log: {stream.read()}") from error
                worker_pid = running["request slots"][0]["pid"]
                if worker_pid not in workers:
                    raise AssertionError(f"body-read request moved from its worker: {running}")

                client.settimeout(5)
                timeout_response = receive_stdout(client)
                if b"FPM_COOPERATIVE_BODY_READ_SHUTDOWN" not in timeout_response:
                    raise AssertionError(f"body-read cooperative terminate did not run its shutdown function: {timeout_response!r}")
                if b"FPM_COOPERATIVE_BODY_READ_RETURNED" in timeout_response:
                    raise AssertionError(f"incomplete body read returned to PHP script after timeout: {timeout_response!r}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    timeout_log = stream.read()
                if "requesting cooperative termination for request key" not in timeout_log:
                    raise AssertionError(f"body-read request did not enter keyed cooperative termination: {timeout_log}")
                if "did not reach a cooperative timeout safe point" in timeout_log:
                    raise AssertionError(f"body-read cooperative termination failed to reach a safe point: {timeout_log}")
                if worker_pid not in worker_pids(master.pid):
                    raise AssertionError(f"cooperative body-read timeout unexpectedly recycled worker: {worker_pids(master.pid)}")

                followup = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5&after_body_read_timeout=1"
                followup_env["REQUEST_URI"] = f"/sleep.php?{followup_env['QUERY_STRING']}"
                try:
                    followup.sendall(build(script, followup_env["QUERY_STRING"], followup_env))
                    followup.shutdown(socket.SHUT_WR)
                    followup.settimeout(5)
                    response = response_json(receive_stdout(followup))
                finally:
                    followup.close()
                if response.get("case") != "sleep" or response.get("pid") != worker_pid:
                    raise AssertionError(f"worker did not serve a request after cooperative body-read cancellation: {response}")
                if client is not None:
                    client.close()
                    client = None
                return

            if signal_target in ("keyed_timeout", "keyed_timeout_max_requests", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_observer_bailout", "keyed_timeout_extension_catch", "keyed_timeout_cpu", "keyed_timeout_cpu_zero", "keyed_timeout_default", "keyed_timeout_noncoroutine_optin", "keyed_timeout_finished"):
                previous_workers = worker_pids(master.pid)
                worker_start_deadline = time.monotonic() + 5
                while time.monotonic() < worker_start_deadline and len(previous_workers) != max_children:
                    time.sleep(0.05)
                    previous_workers = worker_pids(master.pid)
                if len(previous_workers) != max_children:
                    raise RuntimeError(f"expected {max_children} workers before timeout test, found {previous_workers}")
                timeout_mode = "spin" if signal_target in ("keyed_timeout_cpu", "keyed_timeout_cpu_zero") else (
                    "terminate-finished" if signal_target == "keyed_timeout_finished"
                    else ("terminate-shutdown-throw" if signal_target == "keyed_timeout_shutdown_exception"
                        else ("terminate-destructor-throw" if signal_target == "keyed_timeout_destructor_exception"
                            else ("terminate-catch-bailout" if signal_target == "keyed_timeout_extension_catch"
                                else ("terminate-sleep" if signal_target == "keyed_timeout"
                                    else ("terminate-loop" if signal_target == "keyed_timeout_max_requests" else "loop")))))
                )
                query_ms = "5" if signal_target == "keyed_timeout_finished" else "1800"
                query_string = f"ms={query_ms}&fpm_trace={timeout_mode}"
                env["QUERY_STRING"] = query_string
                env["REQUEST_URI"] = f"/sleep.php?{query_string}"
                client.sendall(build(script, query_string, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(8)
                expected_slot_state = "Ending" if signal_target == "keyed_timeout_finished" else "Running"
                running = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("state") == expected_slot_state,
                    f"keyed request reached {expected_slot_state} before terminate timeout",
                    query="json&full&requests",
                )
                timed_slot = running["request slots"][0]
                if timed_slot.get("query string") != query_string or not timed_slot.get("key"):
                    raise AssertionError(f"keyed timeout candidate is missing request identity: {timed_slot}")
                worker_pid = timed_slot["pid"]
                if signal_target in ("keyed_timeout_cpu", "keyed_timeout_cpu_zero"):
                    sibling_client = socket.create_connection(("127.0.0.1", port), timeout=2)
                    sibling_query = "ms=5"
                    env["QUERY_STRING"] = sibling_query
                    env["REQUEST_URI"] = f"/sleep.php?{sibling_query}"
                    try:
                        sibling_client.sendall(build(script, sibling_query, env))
                        sibling_client.shutdown(socket.SHUT_WR)
                        sibling_client.settimeout(5)
                        sibling_response = response_json(receive_stdout(sibling_client))
                    finally:
                        sibling_client.close()
                    if sibling_response.get("case") != "sleep" or sibling_response.get("pid") == worker_pid or sibling_response.get("pid") not in previous_workers:
                        raise AssertionError(f"idle sibling worker failed to serve while CPU-bound peer was busy: target={worker_pid}; workers={previous_workers}; response={sibling_response}")
                    still_busy = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 1
                        and status["request slots"][0].get("pid") == worker_pid,
                        "CPU-bound worker remains isolated while sibling handles another request",
                        query="json&full&requests",
                    )
                    if still_busy["request slots"][0].get("query string") != query_string:
                        raise AssertionError(f"CPU-bound target request changed while sibling was serving: {still_busy}")
                if signal_target == "keyed_timeout_default":
                    trace_mappings = small_shared_mappings_kb(worker_pid)
                    if trace_mappings:
                        raise AssertionError(f"pool without slowlog timeout unexpectedly reserved trace sidecar pages: {trace_mappings}")
                timeout_fastcgi_stderr = bytearray()
                try:
                    timeout_response = receive_stdout(client, timeout_fastcgi_stderr)
                except (OSError, ConnectionError):
                    timeout_response = None
                client.close()
                client = None
                if signal_target == "keyed_timeout_extension_catch":
                    log_deadline = time.monotonic() + 2
                    timeout_log = ""
                    while time.monotonic() < log_deadline:
                        with open(log_path, encoding="utf-8", errors="replace") as stream:
                            timeout_log = stream.read()
                        if "cooperative terminate bailout was caught inside an extension" in timeout_log:
                            break
                        time.sleep(0.05)
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    timeout_log = stream.read()
                if "execution timed out" not in timeout_log or query_string not in timeout_log:
                    raise AssertionError(f"timeout log did not identify the timed out request: {timeout_log}")
                if signal_target in ("keyed_timeout", "keyed_timeout_max_requests"):
                    if timeout_response is None or b"FPM_COOPERATIVE_TERMINATE_SHUTDOWN" not in timeout_response:
                        raise AssertionError(f"PHP shutdown function did not run after cooperative termination: response={timeout_response!r}; log={timeout_log}")
                    shutdown_marker = timeout_response.find(b"FPM_COOPERATIVE_TERMINATE_SHUTDOWN")
                    destructor_marker = timeout_response.find(b"FPM_COOPERATIVE_TERMINATE_DESTRUCTOR")
                    if destructor_marker < 0 or destructor_marker < shutdown_marker:
                        raise AssertionError(f"request-shutdown destructor did not run after shutdown functions: {timeout_response!r}")
                    if b"FPM_COOPERATIVE_TERMINATE_CAUGHT" in timeout_response:
                        raise AssertionError(f"PHP try/catch intercepted the FPM terminate bailout: {timeout_response!r}")
                    if b"FPM_COOPERATIVE_TERMINATE_FINALLY" in timeout_response:
                        raise AssertionError(f"cooperative Zend bailout unexpectedly ran PHP finally code; update the cancellation-semantics assertion: {timeout_response!r}")
                elif signal_target == "keyed_timeout_shutdown_exception":
                    markers = (
                        b"FPM_TERMINATE_SHUTDOWN_THROW",
                        b"FPM_TERMINATE_SHUTDOWN_EXCEPTION_HANDLED",
                        b"FPM_TERMINATE_SHUTDOWN_AFTER_THROW",
                    )
                    positions = [timeout_response.find(marker) if timeout_response else -1 for marker in markers]
                    if any(position < 0 for position in positions) or positions != sorted(positions):
                        raise AssertionError(f"shutdown exception handling/order was incomplete after cooperative terminate: response={timeout_response!r}; log={timeout_log}")
                elif signal_target == "keyed_timeout_destructor_exception":
                    markers = (
                        b"FPM_TERMINATE_SHUTDOWN_BEFORE_DESTRUCTOR",
                        b"FPM_TERMINATE_DESTRUCTOR_THROW",
                        b"FPM_TERMINATE_DESTRUCTOR_EXCEPTION_HANDLED",
                    )
                    positions = [timeout_response.find(marker) if timeout_response else -1 for marker in markers]
                    if any(position < 0 for position in positions) or positions != sorted(positions):
                        raise AssertionError(f"destructor exception handling/order was incomplete after cooperative terminate: response={timeout_response!r}; log={timeout_log}")
                elif signal_target == "keyed_timeout_observer_bailout":
                    if timeout_response and any(marker in timeout_response for marker in (
                        b"FPM_COOPERATIVE_TERMINATE_SHUTDOWN",
                        b"FPM_TERMINATE_SHUTDOWN_THROW",
                        b"FPM_TERMINATE_SHUTDOWN_BEFORE_DESTRUCTOR",
                    )):
                        raise AssertionError(f"observer bailout unexpectedly continued into PHP shutdown handlers: {timeout_response!r}")
                elif signal_target == "keyed_timeout_extension_catch":
                    if timeout_response is None or b"FPM_TERMINATE_BAILOUT_CAUGHT_BY_EXTENSION" not in timeout_response or b"FPM_TERMINATE_AFTER_EXTENSION_CATCH" not in timeout_response or b'"case":"sleep"' not in timeout_response:
                        raise AssertionError(f"extension-caught bailout did not continue into the normal PHP response before worker cleanup: response={timeout_response!r}; log={timeout_log}")

                if signal_target in ("keyed_timeout", "keyed_timeout_max_requests", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_observer_bailout", "keyed_timeout_extension_catch"):
                    if signal_target not in ("keyed_timeout_extension_catch", "keyed_timeout_observer_bailout") and timeout_response is not None and b'"case":"sleep"' in timeout_response:
                        raise AssertionError(f"cooperatively timed out request unexpectedly produced the normal PHP response: response={timeout_response!r}; log={timeout_log}")
                    if "request key" not in timeout_log or "requesting cooperative termination" not in timeout_log:
                        raise AssertionError(f"timeout was not handled by the keyed cooperative path: {timeout_log}")
                    if signal_target == "keyed_timeout_observer_bailout":
                        deadline = time.monotonic() + 6
                        remaining_workers = worker_pids(master.pid)
                        while time.monotonic() < deadline and worker_pid in remaining_workers:
                            if master.poll() is not None:
                                raise AssertionError(f"FPM master exited after fail-closed bailout ({signal_target})")
                            time.sleep(0.05)
                            remaining_workers = worker_pids(master.pid)
                        if worker_pid in remaining_workers:
                            raise AssertionError(f"observer bailout did not fail-close/recycle the worker: {remaining_workers}; log={timeout_log}")
                    elif signal_target in ("keyed_timeout", "keyed_timeout_shutdown_exception", "keyed_timeout_destructor_exception", "keyed_timeout_extension_catch"):
                        wait_status(
                            status_port,
                            lambda status: status.get("request slots") == []
                            and status.get("processes", [{}])[0].get("state") != "Running",
                            "worker cleanup after cooperative request timeout",
                            query="json&full&requests",
                        )
                        if worker_pid not in worker_pids(master.pid):
                            with open(log_path, encoding="utf-8", errors="replace") as stream:
                                reuse_log = stream.read()
                            raise AssertionError(f"cooperative timeout unexpectedly recycled worker {worker_pid}: log={reuse_log}; FastCGI stderr={timeout_fastcgi_stderr.decode('utf-8', errors='replace')}")
                        next_client = socket.create_connection(("127.0.0.1", port), timeout=2)
                        env["QUERY_STRING"] = "ms=5"
                        env["REQUEST_URI"] = "/sleep.php?ms=5"
                        try:
                            next_client.sendall(build(script, "ms=5", env))
                            next_client.shutdown(socket.SHUT_WR)
                            next_client.settimeout(5)
                            next_response = response_json(receive_stdout(next_client))
                        finally:
                            next_client.close()
                        if next_response.get("pid") != worker_pid or next_response.get("case") != "sleep":
                            with open(log_path, encoding="utf-8", errors="replace") as stream:
                                reuse_log = stream.read()
                            raise AssertionError(f"worker did not serve a later request after scoped timeout: {next_response}; expected pid={worker_pid}; timeout_response={timeout_response!r}; log={reuse_log}; FastCGI stderr={timeout_fastcgi_stderr.decode('utf-8', errors='replace')}")
                    else:
                        deadline = time.monotonic() + 6
                        remaining_workers = worker_pids(master.pid)
                        while time.monotonic() < deadline and worker_pid in remaining_workers:
                            if master.poll() is not None:
                                raise AssertionError("FPM master exited after pm.max_requests cooperative timeout")
                            time.sleep(0.05)
                            remaining_workers = worker_pids(master.pid)
                        if worker_pid in remaining_workers:
                            raise AssertionError(f"pm.max_requests did not recycle cooperative-timeout worker: {remaining_workers}")
                else:
                    deadline = time.monotonic() + 6
                    remaining_workers = worker_pids(master.pid)
                    while time.monotonic() < deadline and worker_pid in remaining_workers:
                        if master.poll() is not None:
                            raise AssertionError("FPM master exited after request terminate timeout")
                        time.sleep(0.05)
                        remaining_workers = worker_pids(master.pid)
                    if worker_pid in remaining_workers:
                        with open(log_path, encoding="utf-8", errors="replace") as stream:
                            fallback_log = stream.read()
                        raise AssertionError(f"request terminate timeout did not recycle worker {worker_pid}: workers={remaining_workers}; log={fallback_log}")
                    if signal_target == "keyed_timeout_noncoroutine_optin":
                        if "requesting cooperative termination" in timeout_log:
                            raise AssertionError(f"non-coroutine FPM unexpectedly entered cooperative termination: {timeout_log}")
                        if timeout_response is not None and b'"case":"sleep"' in timeout_response:
                            raise AssertionError(f"non-coroutine worker returned a normally completed response after timeout: {timeout_response!r}")
                        replacement_deadline = time.monotonic() + 6
                        replacement_workers = worker_pids(master.pid)
                        while time.monotonic() < replacement_deadline and (len(replacement_workers) != max_children or worker_pid in replacement_workers):
                            if master.poll() is not None:
                                raise AssertionError("FPM master exited instead of replacing the timed-out non-coroutine worker")
                            time.sleep(0.05)
                            replacement_workers = worker_pids(master.pid)
                        if len(replacement_workers) != max_children or worker_pid in replacement_workers:
                            raise AssertionError(f"non-coroutine cooperative=yes did not retain legacy worker recycle: old={worker_pid}; workers={replacement_workers}; log={timeout_log}")
                        next_client = socket.create_connection(("127.0.0.1", port), timeout=2)
                        next_query = "ms=5"
                        next_env = dict(env)
                        next_env["QUERY_STRING"] = next_query
                        next_env["REQUEST_URI"] = f"/sleep.php?{next_query}"
                        try:
                            next_client.sendall(build(script, next_query, next_env))
                            next_client.shutdown(socket.SHUT_WR)
                            next_client.settimeout(5)
                            next_response = response_json(receive_stdout(next_client))
                        finally:
                            next_client.close()
                        if next_response.get("pid") not in replacement_workers or next_response.get("pid") == worker_pid or next_response.get("case") != "sleep":
                            raise AssertionError(f"replacement non-coroutine worker did not serve a follow-up request: response={next_response}; expected={replacement_workers}; old={worker_pid}")
                        recovered_status = wait_status(
                            status_port,
                            lambda status: status.get("request slots") == []
                            and status.get("total processes") == max_children,
                            "replacement non-coroutine worker serving a follow-up request",
                            query="json&full&requests",
                        )
                        if worker_pid in [process.get("pid") for process in recovered_status.get("processes", [])]:
                            raise AssertionError(f"timed-out non-coroutine worker remained in status: {recovered_status}")
                    if signal_target in ("keyed_timeout_cpu", "keyed_timeout_cpu_zero"):
                        expected_grace = "1s" if signal_target == "keyed_timeout_cpu" else "0s"
                        if f"did not reach a cooperative timeout safe point within {expected_grace}" not in timeout_log:
                            raise AssertionError(f"CPU-bound timeout did not use configured {expected_grace} worker fallback: {timeout_log}")
                        replacement_deadline = time.monotonic() + 6
                        replacement_workers = worker_pids(master.pid)
                        while time.monotonic() < replacement_deadline and (len(replacement_workers) != max_children or worker_pid in replacement_workers):
                            if master.poll() is not None:
                                raise AssertionError("FPM master exited instead of replacing the CPU-bound worker")
                            time.sleep(0.05)
                            replacement_workers = worker_pids(master.pid)
                        if len(replacement_workers) != max_children or worker_pid in replacement_workers:
                            raise AssertionError(f"CPU-bound timeout did not restore the static worker pool: expected={max_children}; old={worker_pid}; workers={replacement_workers}")
                        next_client = socket.create_connection(("127.0.0.1", port), timeout=2)
                        next_query = "ms=5"
                        env["QUERY_STRING"] = next_query
                        env["REQUEST_URI"] = f"/sleep.php?{next_query}"
                        try:
                            next_client.sendall(build(script, next_query, env))
                            next_client.shutdown(socket.SHUT_WR)
                            next_client.settimeout(5)
                            next_response = response_json(receive_stdout(next_client))
                        finally:
                            next_client.close()
                        if next_response.get("pid") not in replacement_workers or next_response.get("pid") == worker_pid or next_response.get("case") != "sleep":
                            raise AssertionError(f"replacement pool did not serve a follow-up request: response={next_response}; expected one of {replacement_workers}, excluding old pid {worker_pid}")
                        recovered_status = wait_status(
                            status_port,
                            lambda status: status.get("request slots") == []
                            and status.get("total processes") == max_children,
                            "replacement pool serving requests after CPU-bound fallback",
                            query="json&full&requests",
                        )
                        replacement_states = {process.get("pid"): process.get("state") for process in recovered_status.get("processes", [])}
                        if worker_pid in replacement_states or next_response.get("pid") not in replacement_states:
                            raise AssertionError(f"status did not show the recovered worker pool: old={worker_pid}; response={next_response}; status={recovered_status}")
                        print(f"CPU_TIMEOUT_RECOVERY old_worker={worker_pid} replacement_workers={replacement_workers} sibling_response={sibling_response['pid']} followup_response={next_response['pid']} states={replacement_states}", flush=True)
                    elif "requesting cooperative termination" in timeout_log:
                        raise AssertionError(f"cooperative terminate ran for a timeout that should use worker-level termination: {timeout_log}")
                    if signal_target == "keyed_timeout_finished" and b"FPM_TRACK_FINISHED_SHUTDOWN_DONE" in (timeout_response or b""):
                        raise AssertionError(f"track_finished timeout unexpectedly let the shutdown handler finish: {timeout_response!r}")
                return

            if signal_target == "pending_churn":
                initial = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 0
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Reading headers",
                    "initial accepted connection before churn requests",
                )
                worker_pid = initial["processes"][0]["pid"]
                baseline_fds = wait_stable_fd_count(worker_pid, "idle baseline before pending churn") - 1
                active_client = client
                pending_sockets = []
                try:
                    for wave in range(3):
                        if wave > 0:
                            active_client = connect_app(port, master)
                        active_ms = 1500 + wave * 100
                        active_env = dict(env)
                        active_env["QUERY_STRING"] = f"ms={active_ms}"
                        active_env["REQUEST_URI"] = f"/sleep.php?ms={active_ms}"
                        active_client.sendall(build(script, f"ms={active_ms}", active_env))
                        active_client.shutdown(socket.SHUT_WR)
                        active_client.settimeout(5)
                        base_count = wave * 3
                        running = wait_status(
                            status_port,
                            lambda status: status.get("accepted conn") == base_count + 1
                            and status.get("processes", [{}])[0].get("state") == "Running",
                            f"churn wave {wave} active request",
                        )
                        if running["processes"][0]["pid"] != worker_pid:
                            raise AssertionError(f"worker PID changed during pending churn wave {wave}: {running}")
                        active_fd_count = wait_stable_fd_count(worker_pid, f"active fd baseline in churn wave {wave}")
                        pending_sockets = []
                        for value in (7 + wave * 2, 8 + wave * 2):
                            pending = connect_app(port, master)
                            pending_env = dict(active_env)
                            pending_env["QUERY_STRING"] = f"ms={value}"
                            pending_env["REQUEST_URI"] = f"/sleep.php?ms={value}"
                            pending.sendall(build(script, f"ms={value}", pending_env))
                            pending.shutdown(socket.SHUT_WR)
                            pending.settimeout(5)
                            pending_sockets.append((value, pending))
                        # Stock behaviour: nothing is admitted on top of the running request; the two
                        # connections wait in the listen backlog until it ends.
                        wait_process_fd_count(
                            worker_pid,
                            active_fd_count,
                            f"no pending transport admitted in churn wave {wave}",
                        )
                        if running["processes"][0]["requests"] != base_count + 1:
                            raise AssertionError(f"request counter changed during pending wave: {running}")
                        active_result = response_json(receive_stdout(active_client))
                        if active_result.get("ms") != active_ms:
                            raise AssertionError(f"active churn response mismatch: {active_result}")
                        for value, pending in pending_sockets:
                            result = response_json(receive_stdout(pending))
                            if result.get("ms") != value:
                                raise AssertionError(f"pending churn response mismatch: {result}")
                            pending.close()
                        pending_sockets.clear()
                        idle = wait_status(
                            status_port,
                            lambda status: status.get("idle processes") == 1
                            and status.get("accepted conn") == base_count + 3,
                            f"churn wave {wave} completes",
                        )
                        if idle["processes"][0]["requests"] != base_count + 3:
                            raise AssertionError(f"request counters drifted in churn wave {wave}: {idle}")
                        active_client.close()
                        active_client = None
                        wait_fd_returns_to(worker_pid, baseline_fds, f"fd cleanup after churn wave {wave}")
                    return
                finally:
                    for _, pending in pending_sockets:
                        pending.close()
                    if active_client is not None:
                        active_client.close()
                    client = None

            if signal_target in ("pending", "pending_sigquit", "pending_max_requests", "pending_disconnect"):
                env["QUERY_STRING"] = "ms=1800"
                env["REQUEST_URI"] = "/sleep.php?ms=1800"
                pending_worker_pid = None
                pending_idle_fd_count = None
                if signal_target in ("pending", "pending_disconnect"):
                    accepted = wait_status(
                        status_port,
                        lambda status: status.get("accepted conn") == 0
                        and status.get("active processes") == 1
                        and status.get("processes", [{}])[0].get("state") == "Reading headers",
                        "initial connection accepted before BEGIN_REQUEST",
                    )
                    pending_worker_pid = accepted["processes"][0]["pid"]
                    pending_idle_fd_count = process_fd_count(pending_worker_pid)
                client.sendall(build(script, "ms=1800", env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(6)
                active = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Running",
                    "first request running before pending connections arrive",
                )
                if active["processes"][0]["requests"] != 1:
                    raise AssertionError(f"unexpected active request count before pending queue: {active}")
                if signal_target in ("pending", "pending_disconnect"):
                    if active["processes"][0]["pid"] != pending_worker_pid:
                        raise AssertionError("worker PID changed between accept and request execution")
                    active_fd_count = wait_stable_fd_count(pending_worker_pid, "active pending-queue fd baseline")

                pending_clients = []
                pending_values = (11, 22) if signal_target == "pending_max_requests" else (11, 22, 33)
                try:
                    for value in pending_values:
                        pending_client = connect_app(port, master)
                        pending_env = dict(env)
                        pending_env["QUERY_STRING"] = f"ms={value}"
                        pending_env["REQUEST_URI"] = f"/sleep.php?ms={value}"
                        if signal_target == "pending_disconnect" and value == pending_values[0]:
                            pending_client.sendall(b"\x01\x01\x00\x01")
                        else:
                            pending_client.sendall(build(script, f"ms={value}", pending_env))
                        pending_client.shutdown(socket.SHUT_WR)
                        pending_client.settimeout(6)
                        pending_clients.append(pending_client)

                    time.sleep(0.2)
                    if signal_target in ("pending", "pending_disconnect"):
                        # A stock worker running a request never accepts: the new connections wait in the listen
                        # backlog, so nothing is queued in the worker on top of its running request.
                        wait_process_fd_count(
                            pending_worker_pid,
                            active_fd_count,
                            "no pending transport accepted while a request is running",
                        )
                    legacy_status = request_status(status_port)
                    if "request slots" in legacy_status:
                        raise AssertionError("legacy full-status JSON changed without the opt-in requests flag")
                    queued_status = request_status(status_port, "json&full&requests")
                    queued_proc = queued_status["processes"][0]
                    if queued_status.get("accepted conn") != 1 or queued_status.get("active processes") != 1:
                        raise AssertionError(f"pending transports changed the active scoreboard: {queued_status}")
                    if queued_proc["requests"] != 1 or queued_proc["state"] != "Running" or not queued_proc["request uri"].endswith("?ms=1800"):
                        raise AssertionError(f"pending transport overwrote active request status: {queued_status}")
                    request_slots = queued_status.get("request slots")
                    if not request_slots or len(request_slots) != 1:
                        raise AssertionError(f"opt-in request slots did not expose exactly one active PHP request: {queued_status}")
                    slot = request_slots[0]
                    if slot.get("state") != "Running" or slot.get("request uri") != "/x.php" or slot.get("query string") != "ms=1800" or slot.get("key", 0) <= 0:
                        raise AssertionError(f"keyed request slot was not updated for the active request: {slot}")
                    if slot.get("request method") != "GET" or not slot.get("script", "").endswith("sleep.php"):
                        raise AssertionError(f"opt-in request slot omitted method or script metadata: {slot}")
                    if slot.get("user") != "-" or slot.get("content length") != 0:
                        raise AssertionError(f"opt-in request slot returned incorrect auth/body metadata: {slot}")

                    if signal_target == "pending_sigquit":
                        os.kill(master.pid, signal.SIGQUIT)
                    elif signal_target == "pending_disconnect":
                        pending_clients[0].close()

                    first = response_json(receive_stdout(client))
                    if first.get("ms") != 1800:
                        raise AssertionError(f"active response mismatch: {first}")
                    if signal_target == "pending_sigquit":
                        for value, pending_client in zip(pending_values, pending_clients):
                            pending_client.settimeout(3)
                            try:
                                if pending_client.recv(1) != b"":
                                    raise AssertionError(f"pending transport ms={value} received unexpected response data")
                            except ConnectionResetError:
                                pass
                        deadline = time.monotonic() + 5
                        while master.poll() is None and time.monotonic() < deadline:
                            time.sleep(0.05)
                        if master.poll() is None:
                            raise AssertionError("FPM master did not exit after SIGQUIT drained pending transports")
                        return
                    if signal_target == "pending_max_requests":
                        for value, pending_client in zip(pending_values, pending_clients):
                            try:
                                result = response_json(receive_stdout(pending_client))
                                if result.get("ms") != value or result.get("pid") == first.get("pid"):
                                    raise AssertionError(f"pending request was served by wrong worker: {result}")
                            except ConnectionError:
                                pass

                        replacement = connect_app(port, master)
                        try:
                            replacement_env = dict(env)
                            replacement_env["QUERY_STRING"] = "ms=5"
                            replacement_env["REQUEST_URI"] = "/sleep.php?ms=5"
                            replacement.sendall(build(script, "ms=5", replacement_env))
                            replacement.shutdown(socket.SHUT_WR)
                            replacement.settimeout(5)
                            replacement_result = response_json(receive_stdout(replacement))
                        finally:
                            replacement.close()
                        if replacement_result.get("pid") == first.get("pid"):
                            raise AssertionError("pm.max_requests did not recycle the active worker")
                        return
                    served = []
                    remaining_pending = zip(pending_values, pending_clients)
                    if signal_target == "pending_disconnect":
                        remaining_pending = list(remaining_pending)[1:]
                    for value, pending_client in remaining_pending:
                        try:
                            result = response_json(receive_stdout(pending_client))
                        except (OSError, ConnectionError) as error:
                            raise AssertionError(f"pending request ms={value} did not complete; scoreboard={request_status(status_port)}") from error
                        served.append(result.get("ms"))
                    expected_served = list(pending_values[1:]) if signal_target == "pending_disconnect" else list(pending_values)
                    if served != expected_served:
                        raise AssertionError(f"pending queue was not drained in FIFO order: {served}")

                    idle = wait_status(
                        status_port,
                        lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                        "idle after bounded pending transports drain",
                        query="json&full&requests",
                    )
                    expected_accepted = 3 if signal_target == "pending_disconnect" else 4
                    expected_requests = expected_accepted
                    if idle.get("accepted conn") != expected_accepted or idle["processes"][0]["requests"] != expected_requests:
                        raise AssertionError(f"pending transport request counts mismatch: {idle}")
                    if signal_target == "pending" and idle.get("request slots") != []:
                        raise AssertionError(f"completed keyed request slots were not reclaimed: {idle}")
                    if signal_target in ("pending", "pending_disconnect"):
                        final_fd_count = process_fd_count(pending_worker_pid)
                        expected_fd_count = pending_idle_fd_count - 1
                        if final_fd_count != expected_fd_count:
                            raise AssertionError(
                                f"worker fd count did not release active and pending sockets: "
                                f"expected={expected_fd_count} after={final_fd_count}"
                            )
                finally:
                    for pending_client in pending_clients:
                        pending_client.close()
                    client.close()
                    client = None
                return

            if signal_target == "keyreuse_snapshot":
                client.close()
                client = None
                wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle before snapshot-generation keepalive reuse test",
                )
                client = connect_app(port, master)
                client.settimeout(8)
                first_query = "ms=220&generation=snapshot-first&fpm_trace=loop"
                first_env = dict(env)
                first_env["QUERY_STRING"] = first_query
                first_env["REQUEST_URI"] = f"/sleep.php?{first_query}"
                first_request = bytearray(build(script, first_query, first_env))
                first_request[10] = 1
                client.sendall(first_request)
                first_running = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("query string") == first_query
                    and status["request slots"][0].get("state") == "Running",
                    "first keepalive generation before safe-point capture",
                    query="json&full&requests",
                )
                first_slot = first_running["request slots"][0]
                first_key = first_slot.get("key")
                if not first_key or first_slot.get("safe-point snapshot captured") is not False:
                    raise AssertionError(f"first request did not start with an uncaptured generation: {first_slot}")
                first_captured = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("key") == first_key
                    and status["request slots"][0].get("safe-point snapshot captured") is True,
                    "first request safe-point snapshot captured",
                    query="json&full&requests",
                )
                first_pid = first_captured["request slots"][0]["pid"]
                first_header = f"pid {first_pid} request key {first_key} (worker safe-point snapshot)"
                first_response = response_json(receive_stdout(client))
                if first_response.get("ms") != 220 or first_response.get("pid") != first_pid:
                    raise AssertionError(f"first snapshot keepalive response mismatch: {first_response}")
                wait_status(
                    status_port,
                    lambda status: status.get("request slots") == [],
                    "first snapshot generation cleared after request completion",
                    query="json&full&requests",
                )

                second_query = "ms=220&generation=snapshot-second&fpm_trace=loop"
                second_env = dict(env)
                second_env["QUERY_STRING"] = second_query
                second_env["REQUEST_URI"] = f"/sleep.php?{second_query}"
                second_request = bytearray(build(script, second_query, second_env))
                second_request[10] = 1
                client.sendall(second_request)
                second_running = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("query string") == second_query
                    and status["request slots"][0].get("state") == "Running",
                    "second keepalive generation starts after prior snapshot cleanup",
                    query="json&full&requests",
                )
                second_slot = second_running["request slots"][0]
                second_key = second_slot.get("key")
                if not second_key or second_key <= first_key or second_slot.get("safe-point snapshot captured") is not False:
                    raise AssertionError(f"new keepalive generation inherited stale capture status: first={first_slot}; second={second_slot}")
                second_captured = wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("key") == second_key
                    and status["request slots"][0].get("safe-point snapshot captured") is True,
                    "second request safe-point snapshot captured under its new generation",
                    query="json&full&requests",
                )
                second_pid = second_captured["request slots"][0]["pid"]
                second_header = f"pid {second_pid} request key {second_key} (worker safe-point snapshot)"
                second_response = response_json(receive_stdout(client))
                if second_response.get("ms") != 220 or second_response.get("pid") != second_pid:
                    raise AssertionError(f"second snapshot keepalive response mismatch: {second_response}")
                wait_status(
                    status_port,
                    lambda status: status.get("request slots") == [],
                    "second snapshot generation cleared after request completion",
                    query="json&full&requests",
                )
                client.close()
                client = None
                with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                    slowlog_text = stream.read()
                for header in (first_header, second_header):
                    if slowlog_text.count(header) != 1:
                        raise AssertionError(f"keepalive snapshot generation was missing/duplicated: header={header}; slowlog={slowlog_text}")
                if slowlog_text.count("(worker safe-point snapshot)") != 2 or "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"keepalive snapshot generations were not captured exactly once: {slowlog_text}")
                return

            if signal_target == "keyreuse":
                client.close()
                client = None
                wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle before keepalive request-key test",
                )
                client = connect_app(port, master)
                client.settimeout(5)
                keepalive_env = dict(env)
                keepalive_env["QUERY_STRING"] = "ms=220"
                keepalive_env["REQUEST_URI"] = "/sleep.php?ms=220"
                first_request = bytearray(build(script, "ms=220", keepalive_env))
                first_request[10] = 1
                client.sendall(first_request)
                first_status = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1
                    and len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("state") == "Running",
                    "first keyed keepalive request running",
                    query="json&full&requests",
                )
                first_slot = first_status["request slots"][0]
                if first_slot.get("query string") != "ms=220":
                    raise AssertionError(f"first request slot query missing: {first_slot}")
                first_response = response_json(receive_stdout(client))
                if first_response.get("ms") != 220:
                    raise AssertionError(f"first keepalive response mismatch: {first_response}")
                wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1 and status.get("request slots") == [],
                    "first request key reclaimed after response",
                    query="json&full&requests",
                )

                second_request = bytearray(build(script, "ms=220", keepalive_env))
                second_request[10] = 1
                client.sendall(second_request)
                second_status = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 2
                    and len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("state") == "Running",
                    "second keyed request on reused keepalive connection",
                    query="json&full&requests",
                )
                second_slot = second_status["request slots"][0]
                if second_slot.get("key", 0) <= first_slot.get("key", 0) or second_slot.get("query string") != "ms=220":
                    raise AssertionError(f"keepalive request key was not regenerated: first={first_slot} second={second_slot}")
                second_response = response_json(receive_stdout(client))
                if second_response.get("ms") != 220:
                    raise AssertionError(f"second keepalive response mismatch: {second_response}")
                wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 2 and status.get("request slots") == [],
                    "second request key reclaimed after response",
                    query="json&full&requests",
                )
                client.close()
                client = None
                return

            if signal_target == "request_cpu_status":
                query_string = "ms=5&fpm_trace=request-cpu-status"
                env["QUERY_STRING"] = query_string
                env["REQUEST_URI"] = f"/sleep.php?{query_string}"
                client.sendall(build(script, query_string, env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                response = response_json(receive_stdout(client))
                if response.get("case") != "request-cpu-status":
                    raise AssertionError(f"request CPU status request response mismatch: {response}")
                ending = wait_status(
                    status_port,
                    lambda current: len(current.get("request slots", [])) == 1
                    and current["request slots"][0].get("state") == "Ending"
                    and current["request slots"][0].get("request cpu") is not None
                    and current["request slots"][0].get("php shutdown started") is True,
                    "PHP shutdown marker and request CPU are visible while the slot remains in Ending",
                    query="json&full&requests",
                )
                ending_slot = ending["request slots"][0]
                cpu_percent = float(ending_slot["request cpu"])
                shutdown_duration_us = ending_slot.get("php shutdown duration")
                if cpu_percent < 10.0 or cpu_percent > 1000.0:
                    raise AssertionError(f"slot request CPU utilization is outside expected bounds: {ending}")
                if not isinstance(shutdown_duration_us, int) or shutdown_duration_us < 0:
                    raise AssertionError(f"PHP shutdown duration is unavailable or invalid: {ending_slot}")
                time.sleep(0.1)
                shutdown_progress = request_status(status_port, "json&full&requests")
                progress_slot = shutdown_progress.get("request slots", [{}])[0]
                if (progress_slot.get("pid") != ending_slot.get("pid")
                        or progress_slot.get("key") != ending_slot.get("key")
                        or progress_slot.get("php shutdown started") is not True
                        or progress_slot.get("php shutdown duration", 0) <= shutdown_duration_us):
                    raise AssertionError(f"PHP shutdown elapsed duration did not advance for the same generation: first={ending_slot}; later={progress_slot}")
                client.close()
                client = None
                completed = wait_status(
                    status_port,
                    lambda current: current.get("request slots") == [],
                    "request CPU generation is cleared after shutdown",
                    query="json&full&requests",
                )
                if completed.get("request slot summary") != {}:
                    raise AssertionError(f"completed request retained a slot summary: {completed}")
                return

            if signal_target == "partial_params_sigquit":
                initial_workers = worker_pids(master.pid)
                deadline = time.monotonic() + 5
                while time.monotonic() < deadline and len(initial_workers) != 1:
                    time.sleep(0.03)
                    initial_workers = worker_pids(master.pid)
                if len(initial_workers) != 1:
                    raise AssertionError(f"expected one worker before partial PARAMS shutdown, found {initial_workers}")
                original_worker = initial_workers[0]
                begin_body = b"\x00\x01\x00\x00\x00\x00\x00\x00"
                partial_params_header = struct.pack("!BBHHBB", 1, 4, 1, 8, 0, 0)
                client.sendall(fastcgi_record(1, 1, begin_body) + partial_params_header + b"xy")
                partial_status = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("requests") == 1
                    and status.get("processes", [{}])[0].get("state") == "Reading headers",
                    "request owner blocked in partial PARAMS before SIGQUIT",
                )
                os.kill(master.pid, signal.SIGQUIT)
                client.settimeout(5)
                try:
                    partial_response = receive_stdout(client)
                except (ConnectionError, OSError):
                    partial_response = None
                if partial_response and b'"case":"sleep"' in partial_response:
                    raise AssertionError(f"incomplete PARAMS unexpectedly executed a PHP request: {partial_response!r}")
                try:
                    master.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    raise AssertionError(f"FPM master did not finish graceful SIGQUIT while owner was blocked in PARAMS; worker={original_worker}; status={partial_status}")
                if master.returncode != 0:
                    with open(log_path, encoding="utf-8", errors="replace") as stream:
                        error_log = stream.read()
                    raise AssertionError(f"FPM failed graceful partial-PARAMS shutdown: exit={master.returncode}; log={error_log}")
                with open(log_path, encoding="utf-8", errors="replace") as stream:
                    error_log = stream.read()
                if ("refusing FPM response-close update" in error_log
                        or "connection scoreboard activity count is inconsistent while closing" in error_log):
                    raise AssertionError(f"shutdown monitor close did not defer to the request owner: {error_log}")
                return

            if signal_target == "scoreboard":
                client.close()
                client = None
                baseline = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "initial idle scoreboard",
                )
                if baseline.get("accepted conn") != 0 or baseline["processes"][0]["requests"] != 0 or baseline["processes"][0]["state"] != "Idle":
                    raise AssertionError(f"unexpected initial scoreboard snapshot: {baseline}")
                client = connect_app(port, master)
                busy = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 0 and status.get("active processes") == 1,
                    "accepted TCP connection before BEGIN_REQUEST",
                )
                proc_status = busy["processes"][0]
                if busy.get("accepted conn") != 0 or proc_status["requests"] != 0 or proc_status["state"] != "Reading headers":
                    raise AssertionError(f"connection-before-BEGIN scoreboard mismatch: {busy}")
                if not 0 <= proc_status["request duration"] < 5_000_000:
                    raise AssertionError(f"TCP accept did not initialize request timing: {proc_status}")

                client.sendall(b"\x01\x01\x00\x01")
                partial_begin = request_status(status_port)
                partial_proc = partial_begin["processes"][0]
                if partial_begin.get("accepted conn") != 0 or partial_proc["requests"] != 0 or partial_proc["state"] != "Reading headers":
                    raise AssertionError(f"partial BEGIN changed application counters: {partial_begin}")
                client.close()
                client = None
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after incomplete BEGIN closes",
                )
                if idle.get("accepted conn") != 0:
                    raise AssertionError(f"incomplete BEGIN counted as an application request: {idle}")

                client = connect_app(port, master)
                wait_status(status_port, lambda status: status.get("active processes") == 1, "GET_VALUES accept")
                management_body = bytes([15, 0]) + b"FCGI_MPXS_CONNS"
                client.sendall(fastcgi_record(9, 0, management_body))
                client.settimeout(5)
                record_type, _ = receive_record(client)
                if record_type != 10:
                    raise AssertionError(f"expected FCGI_GET_VALUES_RESULT, got type {record_type}")
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after GET_VALUES",
                )
                if idle.get("accepted conn") != 0 or idle["processes"][0]["requests"] != 0:
                    raise AssertionError(f"GET_VALUES changed application request counters: {idle}")
                management_app_env = dict(env)
                management_app_env["QUERY_STRING"] = "ms=5"
                management_app_env["REQUEST_URI"] = "/sleep.php?ms=5"
                client.sendall(build(script, "ms=5", management_app_env))
                client.settimeout(5)
                management_then_app = response_json(receive_stdout(client))
                if management_then_app.get("case") != "sleep":
                    raise AssertionError(f"application request after GET_VALUES failed: {management_then_app}")
                client.close()
                client = None
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after application following GET_VALUES",
                )
                if idle.get("accepted conn") != 1 or idle["processes"][0]["requests"] != 1:
                    raise AssertionError(f"application after GET_VALUES was not counted once: {idle}")

                client = connect_app(port, master)
                fresh_connection = wait_status(
                    status_port,
                    lambda status: status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Reading headers",
                    "new TCP connection before its first FastCGI request",
                    query="json&full&requests",
                )
                fresh_proc = fresh_connection["processes"][0]
                if (fresh_connection.get("accepted conn") != 1 or fresh_proc.get("requests") != 1
                        or fresh_proc.get("request uri") != "-" or fresh_proc.get("request method") != "-"
                        or fresh_proc.get("script") != "-" or fresh_proc.get("content length") != 0):
                    raise AssertionError(f"new connection status leaked details from the previous request: {fresh_connection}")
                if fresh_connection.get("request slots") != [] or fresh_connection.get("request slot summary") != {}:
                    raise AssertionError(f"new TCP connection before BEGIN unexpectedly has a request slot: {fresh_connection}")
                client.close()
                client = None
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after new connection closes before BEGIN",
                )
                if idle.get("accepted conn") != 1 or idle["processes"][0]["requests"] != 1:
                    raise AssertionError(f"connection without BEGIN changed request counters: {idle}")

                client = connect_app(port, master)
                wait_status(status_port, lambda status: status.get("active processes") == 1, "unsupported record accept")
                client.sendall(fastcgi_record(2, 1))
                client.close()
                client = None
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after unsupported record closes",
                )
                if idle.get("accepted conn") != 1 or idle["processes"][0]["requests"] != 1:
                    raise AssertionError(f"unsupported record changed application counters: {idle}")

                client = connect_app(port, master)
                wait_status(status_port, lambda status: status.get("active processes") == 1, "valid BEGIN accept")
                begin_body = b"\x00\x01\x00\x00\x00\x00\x00\x00"
                partial_params_header = struct.pack("!BBHHBB", 1, 4, 1, 8, 0, 0)
                client.sendall(fastcgi_record(1, 1, begin_body) + partial_params_header)
                partial_params = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 2 and status.get("active processes") == 1,
                    "valid BEGIN before incomplete PARAMS",
                )
                proc_status = partial_params["processes"][0]
                if proc_status["requests"] != 2 or proc_status["state"] != "Reading headers":
                    raise AssertionError(f"valid BEGIN did not count exactly once: {partial_params}")
                client.close()
                client = None
                idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after partial PARAMS closes",
                )
                if idle.get("accepted conn") != 2 or idle["processes"][0]["requests"] != 2:
                    raise AssertionError(f"partial PARAMS request count mismatch: {idle}")

                client = connect_app(port, master)
                active_env = dict(env)
                active_env["QUERY_STRING"] = "ms=500"
                active_env["REQUEST_URI"] = "/sleep.php?ms=500"
                client.sendall(build(script, "ms=500", active_env))
                client.settimeout(5)
                running = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 3
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Running",
                    "PHP request running stage",
                )
                running_proc = running["processes"][0]
                if running_proc["requests"] != 3 or not running_proc["request uri"].endswith("?ms=500"):
                    raise AssertionError(f"running request status data mismatch: {running}")
                active_stdout = receive_stdout(client)
                if b'"case":"sleep"' not in active_stdout:
                    raise AssertionError("active PHP request did not complete with the expected response")
                client.close()
                client = None
                final_idle = wait_status(
                    status_port,
                    lambda status: status.get("idle processes") == 1 and status.get("active processes") == 0,
                    "idle after running request completes",
                )
                if final_idle.get("accepted conn") != 3 or final_idle["processes"][0]["requests"] != 3:
                    raise AssertionError(f"final request counters mismatch: {final_idle}")
                return

            if signal_target == "max_requests":
                env["QUERY_STRING"] = "ms=5"
                env["REQUEST_URI"] = "/sleep.php?ms=5"
                request = bytearray(build(script, "ms=5", env))
                request[10] = 1
                client.sendall(request)
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                first = response_json(receive_stdout(client))
                if client.recv(1) != b"":
                    raise AssertionError("worker kept a keepalive connection after max_requests")
                client.close()
                client = None

                second_client = None
                for _ in range(120):
                    if master.poll() is not None:
                        raise RuntimeError("php-fpm exited while recycling the max_requests worker")
                    try:
                        second_client = socket.create_connection(("127.0.0.1", port), timeout=0.1)
                        break
                    except OSError:
                        time.sleep(0.05)
                if second_client is None:
                    raise RuntimeError("replacement worker did not accept the next connection")
                try:
                    second_client.sendall(build(script, "ms=5", env))
                    second_client.shutdown(socket.SHUT_WR)
                    second_client.settimeout(5)
                    second = response_json(receive_stdout(second_client))
                finally:
                    second_client.close()

                if first["pid"] == second["pid"]:
                    raise AssertionError("worker PID did not change after pm.max_requests")
                return

            if signal_target == "max_requests_keepalive":
                client.settimeout(8)
                first_query = "ms=250&budget=first"
                first_env = dict(env)
                first_env["QUERY_STRING"] = first_query
                first_env["REQUEST_URI"] = f"/sleep.php?{first_query}"
                first_request = bytearray(build(script, first_query, first_env))
                first_request[10] = 1
                client.sendall(first_request)
                first_running = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1
                    and status.get("processes", [{}])[0].get("requests") == 1
                    and status.get("processes", [{}])[0].get("state") == "Running",
                    "first application request on max_requests keepalive connection",
                )
                first_worker = first_running["processes"][0]["pid"]
                first_response = response_json(receive_stdout(client))
                if first_response.get("pid") != first_worker or first_response.get("ms") != 250:
                    raise AssertionError(f"first max_requests keepalive response mismatch: {first_response}; status={first_running}")
                first_idle = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 1
                    and status.get("processes", [{}])[0].get("requests") == 1
                    and status.get("processes", [{}])[0].get("state") == "Idle",
                    "worker idle between two requests on a keepalive connection",
                )
                if first_idle["processes"][0]["pid"] != first_worker:
                    raise AssertionError(f"worker changed before reaching pm.max_requests: {first_idle}")

                second_query = "ms=500&budget=second"
                second_env = dict(env)
                second_env["QUERY_STRING"] = second_query
                second_env["REQUEST_URI"] = f"/sleep.php?{second_query}"
                second_request = bytearray(build(script, second_query, second_env))
                second_request[10] = 1
                client.sendall(second_request)
                second_running = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("requests") == 2
                    and status.get("processes", [{}])[0].get("request uri", "").endswith("budget=second"),
                    "second application request reaches pm.max_requests on same keepalive",
                )
                if second_running["processes"][0]["pid"] != first_worker:
                    raise AssertionError(f"second keepalive request changed worker unexpectedly: {second_running}")
                second_response = response_json(receive_stdout(client))
                if second_response.get("pid") != first_worker or second_response.get("ms") != 500:
                    raise AssertionError(f"second max_requests keepalive response mismatch: {second_response}")
                if client.recv(1) != b"":
                    raise AssertionError("FPM did not close keepalive after the second request reached pm.max_requests")
                client.close()
                client = None

                replacement = wait_status(
                    status_port,
                    lambda status: status.get("total processes") == 1
                    and status.get("processes", [{}])[0].get("pid") != first_worker
                    and status.get("processes", [{}])[0].get("requests") == 0,
                    "replacement worker after two requests on one keepalive connection",
                )
                followup_client = connect_app(port, master)
                try:
                    followup_client.sendall(build(script, "ms=5", env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("pid") != replacement["processes"][0]["pid"] or followup_response.get("case") != "sleep":
                    raise AssertionError(f"replacement after keepalive request budget did not serve follow-up: response={followup_response}; status={replacement}")
                return

            if signal_target == "initial_data_timeout":
                stalled_status = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 0
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Reading headers"
                    and status.get("processes", [{}])[0].get("requests") == 0,
                    "accepted silent connection before BEGIN_REQUEST",
                )
                next_query = "ms=5&after_silent_connect=1"
                next_env = dict(env)
                next_env["QUERY_STRING"] = next_query
                next_env["REQUEST_URI"] = f"/sleep.php?{next_query}"
                next_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                try:
                    next_client.sendall(build(script, next_query, next_env))
                    next_client.shutdown(socket.SHUT_WR)
                    close_started = time.monotonic()
                    client.settimeout(7)
                    try:
                        if client.recv(1) != b"":
                            raise AssertionError("silent FastCGI connection unexpectedly returned payload")
                    except ConnectionResetError:
                        pass
                    except socket.timeout as error:
                        raise AssertionError(f"silent connection was not closed within the initial request read deadline: {stalled_status}") from error
                    if time.monotonic() - close_started > 6.5:
                        raise AssertionError("silent connection exceeded the 5-second initial request read deadline")
                    next_client.settimeout(5)
                    next_response = response_json(receive_stdout(next_client))
                finally:
                    next_client.close()
                if next_response.get("case") != "sleep":
                    raise AssertionError(f"pending request was not dispatched after silent-connection timeout: {next_response}")
                return

            if signal_target == "slow_frame_timeout":
                slow_query = "ms=5&slow_frame=partial"
                slow_env = dict(env)
                slow_env["QUERY_STRING"] = slow_query
                slow_env["REQUEST_URI"] = f"/sleep.php?{slow_query}"
                slow_request = build(script, slow_query, slow_env)
                client.sendall(slow_request[:4])
                partial_status = wait_status(
                    status_port,
                    lambda status: status.get("accepted conn") == 0
                    and status.get("active processes") == 1
                    and status.get("processes", [{}])[0].get("state") == "Reading headers",
                    "slow client has started a partial FastCGI header",
                )

                next_query = "ms=5&slow_frame=followup"
                next_env = dict(env)
                next_env["QUERY_STRING"] = next_query
                next_env["REQUEST_URI"] = f"/sleep.php?{next_query}"
                next_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                try:
                    next_client.sendall(build(script, next_query, next_env))
                    next_client.shutdown(socket.SHUT_WR)

                    time.sleep(2)
                    client.sendall(slow_request[4:8])
                    time.sleep(2)
                    client.sendall(slow_request[8:16])
                    client.settimeout(2)
                    try:
                        if client.recv(1) != b"":
                            raise AssertionError("incomplete slow FastCGI frame unexpectedly produced response data")
                    except ConnectionResetError:
                        pass
                    except socket.timeout as error:
                        raise AssertionError(f"slow frame exceeded the absolute parse deadline without closing: {partial_status}") from error

                    next_client.settimeout(5)
                    next_response = response_json(receive_stdout(next_client))
                finally:
                    next_client.close()
                if next_response.get("case") != "sleep" or next_response.get("pid") != partial_status["processes"][0]["pid"]:
                    raise AssertionError(f"pending request did not run after slow FastCGI frame timed out: {next_response}; status={partial_status}")

                valid_query = "ms=5&slow_frame=valid-fragments"
                valid_env = dict(env)
                valid_env["QUERY_STRING"] = valid_query
                valid_env["REQUEST_URI"] = f"/sleep.php?{valid_query}"
                valid_request = build(script, valid_query, valid_env)
                valid_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                try:
                    valid_client.sendall(valid_request[:4])
                    time.sleep(0.3)
                    valid_client.sendall(valid_request[4:16])
                    time.sleep(0.3)
                    valid_client.sendall(valid_request[16:])
                    valid_client.shutdown(socket.SHUT_WR)
                    valid_client.settimeout(5)
                    valid_response = response_json(receive_stdout(valid_client))
                finally:
                    valid_client.close()
                if valid_response.get("case") != "sleep":
                    raise AssertionError(f"valid fragmented FastCGI request failed before frame deadline: {valid_response}")
                return

            if signal_target == "handoff":
                env["QUERY_STRING"] = "ms=5"
                env["REQUEST_URI"] = "/sleep.php?ms=5"
                keepalive_request = bytearray(build(script, "ms=5", env))
                keepalive_request[10] = 1
                client.sendall(keepalive_request)
                client.settimeout(5)

                first = response_json(receive_stdout(client))
                client.sendall(keepalive_request)
                same_connection = response_json(receive_stdout(client))
                if first["pid"] != same_connection["pid"]:
                    raise AssertionError("existing keepalive connection changed worker before handoff")

                second_client = None
                for _ in range(120):
                    if master.poll() is not None:
                        raise RuntimeError("php-fpm exited while waiting for keepalive handoff")
                    try:
                        second_client = socket.create_connection(("127.0.0.1", port), timeout=0.1)
                        break
                    except OSError:
                        time.sleep(0.05)
                if second_client is None:
                    raise RuntimeError("new client did not connect while keepalive was idle")
                try:
                    second_client.sendall(build(script, "ms=5", env))
                    second_client.shutdown(socket.SHUT_WR)
                    second_client.settimeout(5)
                    second = response_json(receive_stdout(second_client))
                finally:
                    second_client.close()

                if first["pid"] != second["pid"]:
                    raise AssertionError("single worker changed PID during keepalive handoff")
                try:
                    if client.recv(1) != b"":
                        raise AssertionError("idle keepalive connection was not closed to admit the new client")
                except ConnectionResetError:
                    pass
                return

            if signal_target == "handoff_partial_stdin":
                base_env = dict(env)
                base_env["QUERY_STRING"] = "ms=5&race=initial"
                base_env["REQUEST_URI"] = "/sleep.php?ms=5&race=initial"
                initial_request = bytearray(build(script, base_env["QUERY_STRING"], base_env))
                initial_request[10] = 1
                client.sendall(initial_request)
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                idle_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "keepalive idle before partial empty-STDIN/listener race",
                )
                workers = worker_pids(master.pid)
                if workers != [first_response.get("pid")]:
                    raise AssertionError(f"unexpected worker before partial-empty-STDIN race: {workers}; status={idle_status}")

                new_query = "ms=5&race=partial-stdin-new"
                new_env = dict(env)
                new_env["QUERY_STRING"] = new_query
                new_env["REQUEST_URI"] = f"/sleep.php?{new_query}"
                new_client = None
                worker_stopped = False
                try:
                    os.kill(first_response["pid"], signal.SIGSTOP)
                    worker_stopped = True
                    client.sendall(struct.pack(">BBHHBB", 1, 5, 1, 0, 3, 0) + bytes([0xaa]))
                    new_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                    new_client.sendall(build(script, new_query, new_env))
                    new_client.shutdown(socket.SHUT_WR)
                finally:
                    if worker_stopped:
                        os.kill(first_response["pid"], signal.SIGCONT)

                new_client.settimeout(5)
                new_response = response_json(receive_stdout(new_client))
                if new_response.get("case") != "sleep" or new_response.get("ms") != 5:
                    raise AssertionError(f"new connection was blocked by incomplete keepalive STDIN padding: {new_response}")
                if new_response.get("pid") != first_response.get("pid"):
                    raise AssertionError(f"single worker PID changed while yielding incomplete keepalive terminator: first={first_response}; new={new_response}")
                try:
                    if client.recv(1) != b"":
                        raise AssertionError("incomplete empty-STDIN keepalive was not closed after pending handoff")
                except ConnectionResetError:
                    pass
                new_client.close()
                new_client = None
                return

            if signal_target == "management_flood":
                workers = worker_pids(master.pid)
                if len(workers) != 1:
                    raise RuntimeError(f"expected one worker before management flood test, found {workers}")
                worker_pid = workers[0]
                management_body = bytes([15, 0]) + b"FCGI_MPXS_CONNS"
                management_request = fastcgi_record(9, 0, management_body)
                client.settimeout(0.5)
                client.sendall(management_request)
                record_type, _ = receive_record(client)
                if record_type != 10:
                    raise AssertionError(f"initial GET_VALUES response type mismatch: {record_type}")
                stop_flood = threading.Event()
                flood_started = threading.Event()
                flood_count = [0]

                def management_flood():
                    batch = management_request * 16
                    try:
                        while not stop_flood.is_set():
                            client.sendall(batch)
                            flood_count[0] += 16
                            flood_started.set()
                    except (OSError, ConnectionError):
                        pass

                flood_thread = threading.Thread(target=management_flood, daemon=True)
                flood_thread.start()
                try:
                    if not flood_started.wait(2):
                        raise AssertionError("GET_VALUES flood did not start")
                    flood_deadline = time.monotonic() + 2
                    while flood_count[0] < 32 and time.monotonic() < flood_deadline:
                        time.sleep(0.001)
                    if flood_count[0] < 32:
                        raise AssertionError(f"GET_VALUES flood did not pipeline enough records: {flood_count[0]}")
                    time.sleep(0.05)
                    app_query = "ms=5&after_get_values_flood=1"
                    app_env = dict(env)
                    app_env["QUERY_STRING"] = app_query
                    app_env["REQUEST_URI"] = f"/sleep.php?{app_query}"
                    extra_client = connect_app(port, master)
                    extra_client.sendall(build(script, app_query, app_env))
                    extra_client.shutdown(socket.SHUT_WR)
                    extra_client.settimeout(2.5)
                    response = response_json(receive_stdout(extra_client))
                finally:
                    stop_flood.set()
                    flood_thread.join(timeout=1)
                    if client is not None:
                        client.close()
                        client = None

                if flood_thread.is_alive():
                    raise AssertionError("GET_VALUES flood thread did not stop after keepalive handoff")
                if flood_count[0] < 32:
                    raise AssertionError(f"GET_VALUES flood did not pipeline enough records during listener handoff: records={flood_count[0]}")
                if response.get("case") != "sleep" or response.get("pid") != worker_pid:
                    raise AssertionError(f"pending application request failed after GET_VALUES flood: {response}")
                final_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == worker_pid
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "application request after GET_VALUES flood",
                )
                if worker_pids(master.pid) != [worker_pid]:
                    raise AssertionError(f"worker was recycled after GET_VALUES flood: {final_status}")
                return

            if signal_target == "keepalive_application_pipeline_fairness":
                pipeline_count = 32
                first_query = "ms=1000&pipeline=active"
                first_env = dict(env)
                first_env["QUERY_STRING"] = first_query
                first_env["REQUEST_URI"] = f"/sleep.php?{first_query}"
                first_request = bytearray(build(script, first_query, first_env))
                first_request[10] = 1
                client.settimeout(8)
                client.sendall(first_request)
                active_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("requests") == 1
                    and status.get("processes", [{}])[0].get("state") == "Running",
                    "first keepalive request running before pipeline fairness test",
                )
                worker_pid = active_status["processes"][0]["pid"]

                pending_client = connect_app(port, master)
                pending_query = "ms=5&pipeline=pending"
                pending_env = dict(env)
                pending_env["QUERY_STRING"] = pending_query
                pending_env["REQUEST_URI"] = f"/sleep.php?{pending_query}"
                pending_client.sendall(build(script, pending_query, pending_env))
                pending_client.shutdown(socket.SHUT_WR)
                pending_client.settimeout(8)
                # Like a stock worker, the listener is not watched while a request is running: the pending
                # connection is accepted once the running request ends, and the assertions below still require
                # it to run before the keepalive pipeline drains.

                pipelined_requests = []
                for index in range(pipeline_count):
                    query = f"ms=5&pipeline={index}"
                    pipeline_env = dict(env)
                    pipeline_env["QUERY_STRING"] = query
                    pipeline_env["REQUEST_URI"] = f"/sleep.php?{query}"
                    request = bytearray(build(script, query, pipeline_env))
                    request[10] = 1
                    pipelined_requests.append(request)
                client.sendall(b"".join(pipelined_requests))

                keepalive_responses = []
                keepalive_reader_errors = []

                def drain_keepalive_pipeline():
                    try:
                        while True:
                            keepalive_responses.append(response_json(receive_stdout(client)))
                    except ConnectionError:
                        pass
                    except Exception as error:
                        keepalive_reader_errors.append(error)

                keepalive_reader = threading.Thread(target=drain_keepalive_pipeline, daemon=True)
                keepalive_reader.start()
                pending_response = response_json(receive_stdout(pending_client))
                keepalive_reader.join(timeout=3)
                if keepalive_reader.is_alive():
                    raise AssertionError("old keepalive was not closed after pending request handoff")
                if keepalive_reader_errors:
                    raise AssertionError(f"keepalive pipeline reader failed: {keepalive_reader_errors[0]}")
                if pending_response.get("case") != "sleep" or pending_response.get("pid") != worker_pid:
                    raise AssertionError(f"pending application did not run on the active worker: {pending_response}")
                if not 0 < len(keepalive_responses) < pipeline_count + 1:
                    raise AssertionError(
                        f"pending application waited for the keepalive pipeline to drain: "
                        f"served_before_handoff={len(keepalive_responses)} total={pipeline_count + 1}"
                    )
                pending_client.close()
                pending_client = None
                client.close()
                client = None
                return

            if signal_target == "keepalive_rejected_listener":
                initial_query = "ms=5&keepalive_rejected_listener=initial"
                initial_env = dict(env)
                initial_env["QUERY_STRING"] = initial_query
                initial_env["REQUEST_URI"] = f"/sleep.php?{initial_query}"
                initial_request = bytearray(build(script, initial_query, initial_env))
                initial_request[10] = 1
                client.sendall(initial_request)
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                if first_response.get("case") != "sleep":
                    raise AssertionError(f"initial keepalive request failed: {first_response}")
                idle_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "keepalive idle before rejected listener connection",
                )
                if worker_pids(master.pid) != [first_response.get("pid")]:
                    raise AssertionError(f"unexpected worker before rejected listener connection: {idle_status}")

                stop_attack = threading.Event()
                attack_started = threading.Event()
                attack_attempts = [0]

                def rejected_client_flood():
                    flood_deadline = time.monotonic() + 4
                    while not stop_attack.is_set() and time.monotonic() < flood_deadline:
                        rejected_client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                        rejected_client.settimeout(0.1)
                        try:
                            rejected_client.bind(("127.0.0.2", 0))
                            rejected_client.connect(("127.0.0.1", port))
                            attack_attempts[0] += 1
                            attack_started.set()
                            try:
                                rejected_client.recv(1)
                            except (OSError, socket.timeout):
                                pass
                        except OSError:
                            pass
                        finally:
                            rejected_client.close()

                attacker = threading.Thread(target=rejected_client_flood, daemon=True)
                attacker.start()
                try:
                    if not attack_started.wait(2):
                        raise AssertionError("allowlist flood could not establish a disallowed connection")
                    time.sleep(0.1)

                    followup_query = "ms=5&keepalive_rejected_listener=followup"
                    followup_env = dict(env)
                    followup_env["QUERY_STRING"] = followup_query
                    followup_env["REQUEST_URI"] = f"/sleep.php?{followup_query}"
                    followup_request = bytearray(build(script, followup_query, followup_env))
                    followup_request[10] = 1
                    client.sendall(followup_request)
                    client.settimeout(1.5)
                    followup_response = response_json(receive_stdout(client))
                    if not attacker.is_alive():
                        raise AssertionError("allowlist flood ended before the keepalive follow-up was served")
                    if followup_response.get("case") != "sleep" or followup_response.get("pid") != first_response.get("pid"):
                        raise AssertionError(
                            f"rejected listener flood closed the keepalive or replaced its worker: first={first_response}; followup={followup_response}"
                        )
                    final_status = wait_status(
                        status_port,
                        lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                        and status.get("processes", [{}])[0].get("state") == "Idle"
                        and status.get("processes", [{}])[0].get("requests") == 2,
                        "same keepalive connection serving during rejected listener flood",
                    )
                    if worker_pids(master.pid) != [first_response.get("pid")]:
                        raise AssertionError(f"worker pool changed during rejected listener flood: {final_status}")
                finally:
                    stop_attack.set()
                    attacker.join(timeout=2)
                if attacker.is_alive():
                    raise AssertionError("allowlist flood thread did not stop")
                if attack_attempts[0] < 2:
                    raise AssertionError(f"allowlist flood was not sustained: attempts={attack_attempts[0]}")
                if master.poll() is not None:
                    raise AssertionError("php-fpm exited during the rejected listener flood")
                return

            if signal_target == "keepalive_idle_timeout":
                initial_query = "ms=5&keepalive_idle_timeout=initial"
                initial_env = dict(env)
                initial_env["QUERY_STRING"] = initial_query
                initial_env["REQUEST_URI"] = f"/sleep.php?{initial_query}"
                initial_request = bytearray(build(script, initial_query, initial_env))
                initial_request[10] = 1
                client.sendall(initial_request)
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                if first_response.get("case") != "sleep":
                    raise AssertionError(f"initial keepalive timeout fixture failed: {first_response}")
                idle_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "keepalive idle before idle-timeout expiration",
                )
                workers = worker_pids(master.pid)
                if workers != [first_response.get("pid")]:
                    raise AssertionError(f"unexpected worker before keepalive idle timeout: {workers}; status={idle_status}")

                stop_attack = threading.Event()
                attack_started = threading.Event()
                attack_attempts = [0]

                def rejected_client_flood():
                    flood_deadline = time.monotonic() + 8
                    while not stop_attack.is_set() and time.monotonic() < flood_deadline:
                        rejected_client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                        rejected_client.settimeout(0.1)
                        try:
                            rejected_client.bind(("127.0.0.2", 0))
                            rejected_client.connect(("127.0.0.1", port))
                            attack_attempts[0] += 1
                            attack_started.set()
                            try:
                                rejected_client.recv(1)
                            except (OSError, socket.timeout):
                                pass
                        except OSError:
                            pass
                        finally:
                            rejected_client.close()

                attacker = threading.Thread(target=rejected_client_flood, daemon=True)
                attacker.start()
                try:
                    if not attack_started.wait(2):
                        raise AssertionError("allowlist flood could not establish a disallowed connection")
                    close_started = time.monotonic()
                    client.settimeout(7)
                    try:
                        if client.recv(1) != b"":
                            raise AssertionError("idle keepalive unexpectedly received data while awaiting its timeout")
                    except ConnectionResetError:
                        pass
                    elapsed = time.monotonic() - close_started
                    if elapsed < 4.0 or elapsed > 6.8:
                        raise AssertionError(f"keepalive idle deadline was reset by rejected listener traffic: elapsed={elapsed:.3f}s")
                    if not attacker.is_alive():
                        raise AssertionError("allowlist flood ended before the keepalive idle deadline")
                finally:
                    stop_attack.set()
                    attacker.join(timeout=2)
                if attacker.is_alive():
                    raise AssertionError("allowlist flood thread did not stop")
                if attack_attempts[0] < 2:
                    raise AssertionError(f"allowlist flood was not sustained during idle timeout: attempts={attack_attempts[0]}")

                followup_query = "ms=5&keepalive_idle_timeout=followup"
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = followup_query
                followup_env["REQUEST_URI"] = f"/sleep.php?{followup_query}"
                followup_client = connect_app(port, master)
                try:
                    followup_client.sendall(build(script, followup_query, followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("case") != "sleep" or followup_response.get("pid") != first_response.get("pid"):
                    raise AssertionError(
                        f"keepalive idle timeout failed to release slot for same-worker follow-up: first={first_response}; followup={followup_response}"
                    )
                final_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 2,
                    "same worker serving after keepalive idle timeout",
                )
                if worker_pids(master.pid) != [first_response.get("pid")]:
                    raise AssertionError(f"worker pool changed after keepalive idle timeout: {final_status}")
                return

            if signal_target == "multi_active_stopping_mailbox":
                second_client = connect_app(port, master)
                short_query = "ms=100&multi_active=stopping-short"
                long_query = "ms=2600&fpm_trace=loop&multi_active=stopping-long"

                def mailbox_env(query):
                    request_env = dict(env)
                    request_env["QUERY_STRING"] = query
                    request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                    return build(script, query, request_env)

                try:
                    client.sendall(mailbox_env(short_query))
                    client.shutdown(socket.SHUT_WR)
                    second_client.sendall(mailbox_env(long_query))
                    second_client.shutdown(socket.SHUT_WR)
                    client.settimeout(8)
                    second_client.settimeout(8)
                    both_running = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 2
                        and {slot.get("query string") for slot in status["request slots"]} == {short_query, long_query}
                        and len({slot.get("pid") for slot in status["request slots"]}) == 1,
                        "both requests running before pm.max_requests stops the worker",
                        query="json&full&requests",
                    )
                    expected_pid = both_running["request slots"][0]["pid"]
                    response_json(receive_stdout(client))
                    sibling = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 1
                        and status["request slots"][0].get("query string") == long_query,
                        "only the long request remaining after pm.max_requests was reached",
                        query="json&full&requests",
                    )
                    sibling_key = sibling["request slots"][0].get("key")
                    deadline = time.monotonic() + 6
                    slowlog_text = ""
                    header = f"pid {expected_pid} request key {sibling_key} (worker safe-point snapshot)"
                    while time.monotonic() < deadline:
                        with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                            slowlog_text = stream.read()
                        if header in slowlog_text:
                            break
                        time.sleep(0.05)
                    long_response = response_json(receive_stdout(second_client))
                finally:
                    second_client.close()
                client.close()
                client = None
                if header not in slowlog_text or "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"in-flight sibling lost its keyed slowlog after worker stop: header={header}; slowlog={slowlog_text}")
                if long_response.get("case") != "sleep" or long_response.get("pid") != expected_pid:
                    raise AssertionError(f"in-flight sibling did not finish normally after worker stop: {long_response}")
                return

            if signal_target == "max_exec_signal_chain":
                warm_env = dict(env)
                warm_env["QUERY_STRING"] = "ms=5"
                warm_env["REQUEST_URI"] = "/sleep.php?ms=5"
                client.sendall(build(script, "ms=5", warm_env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(5)
                warm_response = response_json(receive_stdout(client))
                client.close()
                client = None
                worker_pid = warm_response.get("pid")
                if warm_response.get("case") != "sleep" or not worker_pid:
                    raise AssertionError(f"warm-up request failed: {warm_response}")

                query = "ms=900&fpm_trace=loop&signal_chain=1"
                request_env = dict(env)
                request_env["QUERY_STRING"] = query
                request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                client = connect_app(port, master)
                client.sendall(build(script, query, request_env))
                client.shutdown(socket.SHUT_WR)
                client.settimeout(8)
                wait_status(
                    status_port,
                    lambda status: len(status.get("request slots", [])) == 1
                    and status["request slots"][0].get("query string") == query,
                    "second request running in a new TSRM context",
                    query="json&full&requests",
                )
                os.kill(worker_pid, signal.SIGRTMIN)
                response = response_json(receive_stdout(client))
                if response.get("case") != "sleep" or response.get("pid") != worker_pid:
                    raise AssertionError(f"unexpected SIGRTMIN disrupted the in-flight request: {response}")
                if worker_pid not in worker_pids(master.pid):
                    raise AssertionError("worker died after an unexpected SIGRTMIN")
                client.close()
                client = None
                followup_client = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5"
                followup_env["REQUEST_URI"] = "/sleep.php?ms=5"
                try:
                    followup_client.sendall(build(script, "ms=5", followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("case") != "sleep" or followup_response.get("pid") != worker_pid:
                    raise AssertionError(f"worker did not serve a follow-up request after unexpected SIGRTMIN: {followup_response}")
                return

            if signal_target == "multi_active_exec_timeout":
                second_client = connect_app(port, master)
                timed_query = "ms=3000&fpm_trace=loop&time_limit=1&multi_active=exec-timeout"
                sibling_query = "ms=2500&multi_active=exec-sibling"

                def timeout_env(query):
                    request_env = dict(env)
                    request_env["QUERY_STRING"] = query
                    request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                    return build(script, query, request_env)

                try:
                    client.sendall(timeout_env(timed_query))
                    client.shutdown(socket.SHUT_WR)
                    second_client.sendall(timeout_env(sibling_query))
                    second_client.shutdown(socket.SHUT_WR)
                    client.settimeout(8)
                    second_client.settimeout(8)
                    both_running = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 2
                        and {slot.get("query string") for slot in status["request slots"]} == {timed_query, sibling_query}
                        and len({slot.get("pid") for slot in status["request slots"]}) == 1,
                        "both requests running before max_execution_time expires",
                        query="json&full&requests",
                    )
                    expected_pid = both_running["request slots"][0]["pid"]
                    timed_stderr = bytearray()
                    timed_stdout = receive_stdout(client, timed_stderr)
                    sibling_response = response_json(receive_stdout(second_client))
                finally:
                    second_client.close()
                client.close()
                client = None
                if b'"case":"sleep"' in timed_stdout:
                    raise AssertionError(f"request with max_execution_time=1 produced a normal response: {timed_stdout!r}")
                if b"Maximum execution time of 1 second exceeded" not in timed_stdout + bytes(timed_stderr):
                    raise AssertionError(f"max_execution_time did not time out its owning request: stdout={timed_stdout!r}; stderr={bytes(timed_stderr)!r}")
                if sibling_response.get("case") != "sleep" or sibling_response.get("pid") != expected_pid:
                    raise AssertionError(f"sibling request was affected by the other request's execution timeout: {sibling_response}")
                if expected_pid not in worker_pids(master.pid):
                    raise AssertionError("worker died when a request hit max_execution_time alongside a sibling request")
                followup_client = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5"
                followup_env["REQUEST_URI"] = "/sleep.php?ms=5"
                try:
                    followup_client.sendall(build(script, "ms=5", followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("case") != "sleep" or followup_response.get("pid") != expected_pid:
                    raise AssertionError(f"worker did not survive a per-request max_execution_time: {followup_response}")
                return

            if signal_target in ("multi_active_sigquit", "multi_active_slowlog"):
                second_client = connect_app(port, master)

                def overlap_env(query):
                    request_env = dict(env)
                    request_env["QUERY_STRING"] = query
                    request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                    return build(script, query, request_env)

                if signal_target == "multi_active_sigquit":
                    first_query = "ms=600&multi_active=sigquit-first"
                    second_query = "ms=600&multi_active=sigquit-second"
                else:
                    first_query = "ms=1600&fpm_trace=loop&multi_active=slowlog-first"
                    second_query = "ms=1600&fpm_trace=loop&multi_active=slowlog-second"
                try:
                    client.sendall(overlap_env(first_query))
                    client.shutdown(socket.SHUT_WR)
                    second_client.sendall(overlap_env(second_query))
                    second_client.shutdown(socket.SHUT_WR)
                    client.settimeout(8)
                    second_client.settimeout(8)
                    both_running = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 2
                        and {slot.get("query string") for slot in status["request slots"]} == {first_query, second_query}
                        and len({slot.get("pid") for slot in status["request slots"]}) == 1,
                        "two requests from separate connections running on one worker",
                        query="json&full&requests",
                    )
                    overlap_pid = both_running["request slots"][0]["pid"]

                    if signal_target == "multi_active_sigquit":
                        os.kill(master.pid, signal.SIGQUIT)
                        first_response = response_json(receive_stdout(client))
                        second_response = response_json(receive_stdout(second_client))
                        master.wait(timeout=8)
                        if master.returncode != 0:
                            with open(log_path, encoding="utf-8", errors="replace") as stream:
                                error_log = stream.read()
                            raise AssertionError(f"FPM did not exit cleanly after SIGQUIT with two in-flight requests: exit={master.returncode}; log={error_log}")
                        for response in (first_response, second_response):
                            if response.get("case") != "sleep" or response.get("pid") != overlap_pid:
                                raise AssertionError(f"in-flight request was not completed on SIGQUIT: {response}; pid={overlap_pid}")
                        return

                    captured = wait_status(
                        status_port,
                        lambda status: len(status.get("request slots", [])) == 2
                        and all(slot.get("safe-point snapshot captured") is True for slot in status["request slots"]),
                        "both overlapping requests captured their own safe-point snapshot",
                        query="json&full&requests",
                    )
                    overlap_keys = [slot.get("key") for slot in captured["request slots"]]
                    if len(set(overlap_keys)) != 2 or not all(overlap_keys):
                        raise AssertionError(f"overlapping slow requests did not get distinct request keys: {captured['request slots']}")
                    response_json(receive_stdout(client))
                    response_json(receive_stdout(second_client))
                finally:
                    second_client.close()
                with open(slowlog_path, encoding="utf-8", errors="replace") as stream:
                    slowlog_text = stream.read()
                for key in overlap_keys:
                    header = f"pid {overlap_pid} request key {key} (worker safe-point snapshot)"
                    if slowlog_text.count(header) != 1:
                        raise AssertionError(f"overlapping slow request trace was missing or duplicated: header={header}; slowlog={slowlog_text}")
                if slowlog_text.count("(worker safe-point snapshot)") != 2 or "+++ dump failed" in slowlog_text:
                    raise AssertionError(f"overlapping slow requests were not each traced exactly once: {slowlog_text}")
                return

            if signal_target in ("multi_active_timeout", "multi_active_max_requests"):
                second_client = connect_app(port, master)
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = "ms=5"
                followup_env["REQUEST_URI"] = "/sleep.php?ms=5"
                if signal_target == "multi_active_timeout":
                    first_query = "ms=1800&fpm_trace=terminate-sleep&multi_active=timed"
                    second_query = "ms=500&multi_active=sibling"
                else:
                    first_query = "ms=400&multi_active=max-requests-first"
                    second_query = "ms=400&multi_active=max-requests-second"

                def multi_active_env(query):
                    request_env = dict(env)
                    request_env["QUERY_STRING"] = query
                    request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                    return build(script, query, request_env)

                try:
                    client.sendall(multi_active_env(first_query))
                    client.shutdown(socket.SHUT_WR)
                    second_client.sendall(multi_active_env(second_query))
                    second_client.shutdown(socket.SHUT_WR)
                    client.settimeout(8)
                    second_client.settimeout(6)
                    second_response = response_json(receive_stdout(second_client))
                    try:
                        first_response = receive_stdout(client)
                    except (OSError, ConnectionError):
                        first_response = None
                finally:
                    second_client.close()
                client.close()
                client = None
                if second_response.get("case") != "sleep":
                    raise AssertionError(f"sibling request failed while another request ran on the same worker: {second_response}")

                if signal_target == "multi_active_timeout":
                    if first_response is None or b"FPM_COOPERATIVE_TERMINATE_SHUTDOWN" not in first_response:
                        raise AssertionError(f"timed-out request was not cooperatively terminated: response={first_response!r}")
                    if b'"case":"sleep"' in first_response:
                        raise AssertionError(f"timed-out request produced a normal response: {first_response!r}")
                    worker_pid = second_response.get("pid")
                    with open(log_path, encoding="utf-8", errors="replace") as stream:
                        timeout_log = stream.read()
                    if "requesting cooperative termination" not in timeout_log or "request key" not in timeout_log:
                        raise AssertionError(f"overlapping timeout did not use the keyed cooperative path: {timeout_log}")
                    wait_status(
                        status_port,
                        lambda status: status.get("request slots") == [],
                        "worker cleanup after a timeout that overlapped another request",
                        query="json&full&requests",
                    )
                    if worker_pid not in worker_pids(master.pid):
                        raise AssertionError(f"a scoped timeout recycled the worker that still served a sibling request: log={timeout_log}")
                    followup_client = connect_app(port, master)
                    try:
                        followup_client.sendall(build(script, "ms=5", followup_env))
                        followup_client.shutdown(socket.SHUT_WR)
                        followup_client.settimeout(5)
                        followup_response = response_json(receive_stdout(followup_client))
                    finally:
                        followup_client.close()
                    if followup_response.get("pid") != worker_pid:
                        raise AssertionError(f"worker did not survive a timeout that overlapped another request: {followup_response}; log={timeout_log}")
                    return

                if first_response is None or b'"case":"sleep"' not in first_response:
                    raise AssertionError(f"request failed while pm.max_requests was reached by a sibling: {first_response!r}")
                first_pid = response_json(first_response).get("pid")
                if first_pid != second_response.get("pid"):
                    raise AssertionError(f"overlapping requests were not served by one worker: first={first_pid}; response={second_response}")
                recycled_deadline = time.monotonic() + 6
                while time.monotonic() < recycled_deadline and second_response.get("pid") in worker_pids(master.pid):
                    if master.poll() is not None:
                        raise RuntimeError("php-fpm master exited after overlapping requests reached pm.max_requests")
                    time.sleep(0.05)
                if second_response.get("pid") in worker_pids(master.pid):
                    raise AssertionError(f"worker was not recycled after two overlapping requests reached pm.max_requests")
                followup_client = connect_app(port, master)
                try:
                    followup_client.sendall(build(script, "ms=5", env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("case") != "sleep" or followup_response.get("pid") == second_response.get("pid"):
                    raise AssertionError(f"replacement worker did not serve after pm.max_requests recycling: {followup_response}")
                return

            if signal_target == "multi_active_overlap":
                second_client = connect_app(port, master)
                try:
                    def overlap_request(tag):
                        query = f"ms=600&multi_active={tag}"
                        request_env = dict(env)
                        request_env["QUERY_STRING"] = query
                        request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                        return build(script, query, request_env)

                    started = time.monotonic()
                    client.sendall(overlap_request("first"))
                    client.shutdown(socket.SHUT_WR)
                    second_client.sendall(overlap_request("second"))
                    second_client.shutdown(socket.SHUT_WR)
                    client.settimeout(5)
                    second_client.settimeout(5)
                    first_response = response_json(receive_stdout(client))
                    second_response = response_json(receive_stdout(second_client))
                    elapsed = time.monotonic() - started
                finally:
                    second_client.close()
                for response in (first_response, second_response):
                    if response.get("case") != "sleep":
                        raise AssertionError(f"overlapping request failed: {response}")
                if first_response.get("pid") != second_response.get("pid"):
                    raise AssertionError(f"overlapping requests were not served by the same worker: {first_response}; {second_response}")
                if elapsed >= 1.0:
                    raise AssertionError(f"two 600ms requests did not overlap on one worker: elapsed={elapsed:.3f}s")
                return

            if signal_target in ("multi_active_overlap_many", "multi_active_overlap_limit"):
                # pm.max_coroutines is no longer capped at 2: one worker must overlap as many requests as
                # configured, and no more than that. Eight requests are sent together; with a limit of 4 they
                # must finish in two waves, with a limit of 8 they must all overlap.
                overlap_limit = 8 if signal_target == "multi_active_overlap_many" else 4
                overlap_count = 8
                overlap_ms = 600 if overlap_limit >= overlap_count else 500
                overlap_clients = [client] + [connect_app(port, master) for _ in range(overlap_count - 1)]
                started = time.monotonic()
                try:
                    for index, overlap_client in enumerate(overlap_clients):
                        query = f"ms={overlap_ms}&multi_active={signal_target}-{index}"
                        request_env = dict(env)
                        request_env["QUERY_STRING"] = query
                        request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                        overlap_client.sendall(build(script, query, request_env))
                        overlap_client.shutdown(socket.SHUT_WR)
                    finishes = []
                    overlap_responses = []
                    for overlap_client in overlap_clients:
                        overlap_client.settimeout(15)
                        overlap_responses.append(response_json(receive_stdout(overlap_client)))
                        finishes.append(time.monotonic() - started)
                finally:
                    for extra_client in overlap_clients[1:]:
                        extra_client.close()
                elapsed = time.monotonic() - started
                worker_pid = overlap_responses[0].get("pid")
                for response in overlap_responses:
                    if response.get("case") != "sleep":
                        raise AssertionError(f"overlapping request failed under pm.max_coroutines={overlap_limit}: {response}")
                    if response.get("pid") != worker_pid or worker_pid not in worker_pids(master.pid):
                        raise AssertionError(f"requests were not all served by the same worker: {overlap_responses}")
                first_wave = sum(1 for finish in finishes if finish < overlap_ms / 1000.0 * 1.6)
                if overlap_limit >= overlap_count:
                    # 8 x 600ms in under 1.1s needs at least five requests in flight at once.
                    if elapsed >= 1.1:
                        raise AssertionError(
                            f"eight {overlap_ms}ms requests did not all overlap on one worker with pm.max_coroutines={overlap_limit}: elapsed={elapsed:.3f}s finishes={[round(f, 3) for f in finishes]}"
                        )
                else:
                    # 8 x 500ms in under 1.9s rules out serial execution (4.0s); a second wave after 0.8s rules
                    # out more than four requests in flight at once.
                    if elapsed >= 1.9:
                        raise AssertionError(
                            f"eight {overlap_ms}ms requests were not overlapped in batches with pm.max_coroutines={overlap_limit}: elapsed={elapsed:.3f}s finishes={[round(f, 3) for f in finishes]}"
                        )
                    if not 1 <= first_wave <= overlap_limit:
                        raise AssertionError(
                            f"pm.max_coroutines={overlap_limit} did not bound one worker to that many overlapping requests: finishes={[round(f, 3) for f in finishes]}"
                        )
                return

            if signal_target == "outbound_then_accept":
                second_client = connect_app(port, master)
                followup_client = None
                upstream = socket.socket()
                upstream.bind(("127.0.0.1", 0))
                upstream.listen(16)
                outbound_port = upstream.getsockname()[1]
                try:
                    def timed_request(sock, query):
                        request_env = dict(env)
                        request_env["QUERY_STRING"] = query
                        request_env["REQUEST_URI"] = f"/sleep.php?{query}"
                        sock.sendall(build(script, query, request_env))
                        sock.shutdown(socket.SHUT_WR)
                        sock.settimeout(5)
                        sent = time.monotonic()
                        response = response_json(receive_stdout(sock))
                        return response, time.monotonic() - sent

                    first_query = f"ms=600&outbound_port={outbound_port}&outbound=first"
                    first_env = dict(env)
                    first_env["QUERY_STRING"] = first_query
                    first_env["REQUEST_URI"] = f"/sleep.php?{first_query}"
                    client.settimeout(5)
                    client.sendall(build(script, first_query, first_env))
                    client.shutdown(socket.SHUT_WR)
                    time.sleep(0.15)
                    second_response, second_elapsed = timed_request(second_client, "ms=1&outbound=second")
                    first_response = response_json(receive_stdout(client))
                    followup_client = connect_app(port, master)
                    followup_response, _ = timed_request(followup_client, "ms=1&outbound=followup")
                finally:
                    upstream.close()
                    second_client.close()
                    if followup_client is not None:
                        followup_client.close()
                for response in (first_response, second_response, followup_response):
                    if response.get("case") != "sleep":
                        raise AssertionError(f"request around an outbound socket failed: {response}")
                pids = {response.get("pid") for response in (first_response, second_response, followup_response)}
                if len(pids) != 1:
                    raise AssertionError(f"worker was recycled around an outbound socket: {first_response}; {second_response}; {followup_response}")
                if second_elapsed >= 0.5:
                    raise AssertionError(f"a request arriving after an outbound socket waited for its sibling: elapsed={second_elapsed:.3f}s")
                return

            if signal_target == "keepalive_reset":
                initial_query = "ms=5&keepalive_reset=initial"
                initial_env = dict(env)
                initial_env["QUERY_STRING"] = initial_query
                initial_env["REQUEST_URI"] = f"/sleep.php?{initial_query}"
                initial_request = bytearray(build(script, initial_query, initial_env))
                initial_request[10] = 1
                client.sendall(initial_request)
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                if first_response.get("case") != "sleep":
                    raise AssertionError(f"initial keepalive reset fixture failed: {first_response}")
                idle_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "keepalive idle before client RST",
                )
                workers = worker_pids(master.pid)
                if workers != [first_response.get("pid")]:
                    raise AssertionError(f"unexpected worker before keepalive reset: {workers}; status={idle_status}")

                client.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0))
                client.close()
                client = None

                followup_query = "ms=5&keepalive_reset=followup"
                followup_env = dict(env)
                followup_env["QUERY_STRING"] = followup_query
                followup_env["REQUEST_URI"] = f"/sleep.php?{followup_query}"
                followup_client = connect_app(port, master)
                try:
                    followup_client.sendall(build(script, followup_query, followup_env))
                    followup_client.shutdown(socket.SHUT_WR)
                    followup_client.settimeout(5)
                    followup_response = response_json(receive_stdout(followup_client))
                finally:
                    followup_client.close()
                if followup_response.get("case") != "sleep" or followup_response.get("pid") != first_response.get("pid"):
                    raise AssertionError(
                        f"keepalive peer reset recycled the worker or blocked follow-up: first={first_response}; followup={followup_response}"
                    )
                final_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 2,
                    "same worker serving after keepalive peer reset",
                )
                if worker_pids(master.pid) != [first_response.get("pid")]:
                    raise AssertionError(f"worker pool changed after keepalive peer reset: {final_status}")
                return

            if signal_target == "handoff_race":
                base_env = dict(env)
                base_env["QUERY_STRING"] = "ms=5&race=initial"
                base_env["REQUEST_URI"] = "/sleep.php?ms=5&race=initial"
                initial_request = bytearray(build(script, base_env["QUERY_STRING"], base_env))
                initial_request[10] = 1
                client.sendall(initial_request)
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                idle_status = wait_status(
                    status_port,
                    lambda status: status.get("processes", [{}])[0].get("pid") == first_response.get("pid")
                    and status.get("processes", [{}])[0].get("state") == "Idle"
                    and status.get("processes", [{}])[0].get("requests") == 1,
                    "keepalive idle before simultaneous request/listener readiness",
                )
                workers = worker_pids(master.pid)
                if workers != [first_response.get("pid")]:
                    raise AssertionError(f"unexpected worker before readiness race: {workers}; status={idle_status}")

                race_env = dict(env)
                race_env["QUERY_STRING"] = "ms=5&race=keepalive"
                race_env["REQUEST_URI"] = "/sleep.php?ms=5&race=keepalive"
                old_request = bytearray(build(script, race_env["QUERY_STRING"], race_env))
                old_request[10] = 1
                new_query = "ms=5&race=new"
                new_env = dict(env)
                new_env["QUERY_STRING"] = new_query
                new_env["REQUEST_URI"] = f"/sleep.php?{new_query}"
                new_client = None
                worker_stopped = False
                try:
                    os.kill(first_response["pid"], signal.SIGSTOP)
                    worker_stopped = True
                    client.sendall(old_request)
                    new_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                    new_client.sendall(build(script, new_query, new_env))
                    new_client.shutdown(socket.SHUT_WR)
                finally:
                    if worker_stopped:
                        os.kill(first_response["pid"], signal.SIGCONT)

                new_client.settimeout(5)
                old_response = response_json(receive_stdout(client))
                new_response = response_json(receive_stdout(new_client))
                if old_response.get("case") != "sleep" or old_response.get("ms") != 5:
                    raise AssertionError(f"queued keepalive request was dropped during simultaneous listener readiness: {old_response}")
                if new_response.get("case") != "sleep" or new_response.get("ms") != 5:
                    raise AssertionError(f"new connection did not run after keepalive request: {new_response}")
                if old_response.get("pid") != first_response.get("pid") or new_response.get("pid") != first_response.get("pid"):
                    raise AssertionError(f"single worker PID changed while resolving keepalive/listener race: first={first_response}; old={old_response}; new={new_response}")
                try:
                    if client.recv(1) != b"":
                        raise AssertionError("old keepalive connection remained open after yielding to queued new connection")
                except ConnectionResetError:
                    pass
                new_client.close()
                new_client = None
                return

            if signal_target == "nonkeepalive_halfopen":
                client.sendall(build(script, "ms=5", env))
                client.settimeout(5)
                first_response = response_json(receive_stdout(client))
                if first_response.get("case") != "sleep":
                    raise AssertionError(f"initial non-keepalive request failed: {first_response}")

                next_query = "ms=5&halfopen=followup"
                next_env = dict(env)
                next_env["QUERY_STRING"] = next_query
                next_env["REQUEST_URI"] = f"/sleep.php?{next_query}"
                next_client = socket.create_connection(("127.0.0.1", port), timeout=5)
                try:
                    next_client.sendall(build(script, next_query, next_env))
                    next_client.shutdown(socket.SHUT_WR)
                    next_client.settimeout(5)
                    next_response = response_json(receive_stdout(next_client))
                finally:
                    next_client.close()
                if next_response.get("case") != "sleep" or next_response.get("pid") != first_response.get("pid"):
                    raise AssertionError(f"follow-up was blocked while non-keepalive peer kept its write side open: first={first_response}; follow-up={next_response}")
                return

            client.sendall(build(script, "ms=1800", env))
            target_pid = master.pid
            if signal_target == "worker":
                for _ in range(100):
                    workers = worker_pids(master.pid)
                    if workers:
                        break
                    time.sleep(0.02)
                if len(workers) != 1:
                    raise RuntimeError(f"expected one worker, found {workers}")
                target_pid = workers[0]

            time.sleep(0.3)
            os.kill(target_pid, signal.SIGQUIT)
            client.settimeout(5)
            body = receive_stdout(client)
            if b'"case":"sleep"' not in body:
                raise AssertionError("response body did not contain the expected sleep result")
        finally:
            if client is not None:
                client.close()
            if extra_client is not None:
                extra_client.close()
            if master.poll() is None:
                master.terminate()
            try:
                master.wait(timeout=3)
            except subprocess.TimeoutExpired:
                master.kill()
                master.wait()


def main():
    # PHP_FPM_CASES=a,b limits the run to those cases; PHP_FPM_CASES=-a skips cases. Filtered-out cases print
    # FILTERED instead of PASS and are not evidence. Without it every case runs.
    selected = {case for case in os.environ.get("PHP_FPM_CASES", "").split(",") if case and not case.startswith("-")}
    excluded = {case[1:] for case in os.environ.get("PHP_FPM_CASES", "").split(",") if case.startswith("-")}
    cases = run_case

    def run_selected(fpm, signal_target, **kwargs):
        if signal_target in excluded or (selected and signal_target not in selected):
            return False
        cases(fpm, signal_target, **kwargs)
        return True

    globals()["run_case"] = run_selected
    fpm = os.path.join(os.environ.get("PHP_PREFIX", "/sddata/DEV/php/build-co-dbg/inst"), "sbin", "php-fpm")
    if not os.path.isfile(fpm):
        raise SystemExit(f"php-fpm not found: {fpm}")

    noncoroutine_fpm = os.environ.get("PHP_FPM_NONCOROUTINE_EXECUTABLE")
    if noncoroutine_fpm:
        if not os.path.isfile(noncoroutine_fpm):
            raise SystemExit(f"non-coroutine php-fpm not found: {noncoroutine_fpm}")
        if run_case(noncoroutine_fpm, "keyed_timeout_noncoroutine_optin"):
            print("PASS non-coroutine cooperative=yes retains worker-level timeout, recycles worker, and serves follow-up", flush=True)
        else:
            print("FILTERED non-coroutine cooperative=yes retains worker-level timeout, recycles worker, and serves follow-up", flush=True)
        if run_case(noncoroutine_fpm, "request_context_admission"):
            print("PASS non-coroutine FPM rejects an untracked request before PHP startup and replaces worker", flush=True)
        else:
            print("FILTERED non-coroutine FPM rejects an untracked request before PHP startup and replaces worker", flush=True)
        if run_case(noncoroutine_fpm, "request_context_duplicate"):
            print("PASS non-coroutine FPM rejects duplicate request generation and replaces worker", flush=True)
        else:
            print("FILTERED non-coroutine FPM rejects duplicate request generation and replaces worker", flush=True)
        if run_case(noncoroutine_fpm, "fastcgi_finished_lifecycle"):
            print("PASS non-coroutine fastcgi_finish_request retains slot through PHP shutdown", flush=True)
        else:
            print("FILTERED non-coroutine fastcgi_finish_request retains slot through PHP shutdown", flush=True)

    verify_concurrency_config_guard(fpm)
    print("PASS pm.max_coroutines accepts 1, 2 and 1000, rejects 0 and 1001 (the 1000 request slot capacity)")

    if run_case(fpm, "multi_active_overlap", max_coroutines=2):
        print("PASS one worker overlaps two requests on separate connections (pm.max_coroutines=2)")
    else:
        print("FILTERED one worker overlaps two requests on separate connections (pm.max_coroutines=2)")
    if run_case(fpm, "multi_active_overlap_many", max_coroutines=8):
        print("PASS one worker overlaps eight requests on separate connections (pm.max_coroutines=8)")
    else:
        print("FILTERED one worker overlaps eight requests on separate connections (pm.max_coroutines=8)")
    if run_case(fpm, "multi_active_overlap_limit", max_coroutines=4):
        print("PASS one worker overlaps at most four requests and serves the other four in a second wave (pm.max_coroutines=4)")
    else:
        print("FILTERED one worker overlaps at most four requests and serves the other four in a second wave (pm.max_coroutines=4)")

    if run_case(fpm, "outbound_then_accept", max_coroutines=2):
        print("PASS an outbound socket in a request leaves the listener usable: next connection is served by the same worker")
    else:
        print("FILTERED an outbound socket in a request leaves the listener usable: next connection is served by the same worker")

    if run_case(fpm, "multi_active_timeout", max_coroutines=2):
        print("PASS a cooperatively timed-out request leaves its overlapping sibling request and the worker intact")
    else:
        print("FILTERED a cooperatively timed-out request leaves its overlapping sibling request and the worker intact")

    if run_case(fpm, "multi_active_max_requests", max_requests=2, max_coroutines=2):
        print("PASS pm.max_requests counts overlapping requests and recycles the worker after both finish")
    else:
        print("FILTERED pm.max_requests counts overlapping requests and recycles the worker after both finish")

    if run_case(fpm, "multi_active_sigquit", max_coroutines=2):
        print("PASS SIGQUIT lets two in-flight requests on one worker finish before a clean exit")
    else:
        print("FILTERED SIGQUIT lets two in-flight requests on one worker finish before a clean exit")

    if run_case(fpm, "multi_active_slowlog", max_coroutines=2):
        print("PASS two slow requests executing together are each traced once under their own request key")
    else:
        print("FILTERED two slow requests executing together are each traced once under their own request key")

    if run_case(fpm, "max_exec_signal_chain"):
        print("PASS an unexpected SIGRTMIN does not recurse through the previous handler or kill the worker")
    else:
        print("FILTERED an unexpected SIGRTMIN does not recurse through the previous handler or kill the worker")

    if run_case(fpm, "multi_active_exec_timeout", max_coroutines=2):
        print("PASS max_execution_time times out its own request without harming the overlapping sibling or worker")
    else:
        print("FILTERED max_execution_time times out its own request without harming the overlapping sibling or worker")

    if run_case(fpm, "multi_active_stopping_mailbox", max_requests=1, max_coroutines=2):
        print("PASS a sibling request keeps its keyed slowlog after pm.max_requests stops the worker")
    else:
        print("FILTERED a sibling request keeps its keyed slowlog after pm.max_requests stops the worker")

    if run_case(fpm, "request_context_admission"):
        print("PASS coroutine FPM rejects an untracked request before PHP startup and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects an untracked request before PHP startup and replaces worker")
    if run_case(fpm, "request_context_duplicate"):
        print("PASS coroutine FPM rejects duplicate request generation and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects duplicate request generation and replaces worker")

    if run_case(fpm, "legacy_begin_accounting_failure"):
        print("PASS coroutine FPM rejects unkeyed legacy BEGIN accounting and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects unkeyed legacy BEGIN accounting and replaces worker")

    if run_case(fpm, "legacy_accept_accounting_failure"):
        print("PASS coroutine FPM rejects unkeyed connection acceptance and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects unkeyed connection acceptance and replaces worker")

    if run_case(fpm, "legacy_lifecycle_accounting_failure"):
        print("PASS coroutine FPM rejects unkeyed legacy request lifecycle wrappers and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects unkeyed legacy request lifecycle wrappers and replaces worker")

    if run_case(fpm, "request_context_owner_mismatch"):
        print("PASS coroutine FPM rejects lifecycle mutation from a non-owner coroutine and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects lifecycle mutation from a non-owner coroutine and replaces worker")

    if run_case(fpm, "request_context_slot_mismatch"):
        print("PASS coroutine FPM rejects stale keyed slot generation before lifecycle mutation and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects stale keyed slot generation before lifecycle mutation and replaces worker")

    if run_case(fpm, "request_context_tracker_idle"):
        print("PASS coroutine FPM rejects idle tracker state before lifecycle mutation and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects idle tracker state before lifecycle mutation and replaces worker")

    if run_case(fpm, "request_context_tracker_admission"):
        print("PASS coroutine FPM rejects idle tracker before PHP startup and replaces worker")
    else:
        print("FILTERED coroutine FPM rejects idle tracker before PHP startup and replaces worker")

    if run_case(fpm, "keepalive_accounting_failure"):
        print("PASS keepalive accounting failure immediately recycles worker and serves follow-up")
    else:
        print("FILTERED keepalive accounting failure immediately recycles worker and serves follow-up")

    if run_case(fpm, "partial_params_sigquit"):
        print("PASS SIGQUIT monitor defers partial-PARAMS close accounting to the owning coroutine")
    else:
        print("FILTERED SIGQUIT monitor defers partial-PARAMS close accounting to the owning coroutine")

    for target in ("worker", "master"):
        run_case(fpm, target)
        print(f"PASS active request drains on SIGQUIT to {target}")

    if run_case(fpm, "max_requests", max_requests=1):
        print("PASS pm.max_requests closes keepalive and recycles worker")
    else:
        print("FILTERED pm.max_requests closes keepalive and recycles worker")

    if run_case(fpm, "max_requests_keepalive", max_requests=2):
        print("PASS pm.max_requests counts applications on a persistent keepalive before recycling")
    else:
        print("FILTERED pm.max_requests counts applications on a persistent keepalive before recycling")

    if run_case(fpm, "handoff"):
        print("PASS new connection takes slot from an idle keepalive")
    else:
        print("FILTERED new connection takes slot from an idle keepalive")

    if run_case(fpm, "keepalive_application_pipeline_fairness"):
        print("PASS pending application runs before a keepalive application pipeline drains")
    else:
        print("FILTERED pending application runs before a keepalive application pipeline drains")

    if run_case(fpm, "handoff_race"):
        print("PASS queued keepalive request is preserved when listener and connection are ready together")
    else:
        print("FILTERED queued keepalive request is preserved when listener and connection are ready together")

    if run_case(fpm, "handoff_partial_stdin"):
        print("PASS pending connection is not blocked by incomplete keepalive empty-STDIN padding")
    else:
        print("FILTERED pending connection is not blocked by incomplete keepalive empty-STDIN padding")

    if run_case(fpm, "keepalive_reset"):
        print("PASS keepalive peer RST closes only its connection and preserves the worker")
    else:
        print("FILTERED keepalive peer RST closes only its connection and preserves the worker")

    if run_case(fpm, "keepalive_idle_timeout"):
        print("PASS idle keepalive times out and releases the slot without recycling the worker")
    else:
        print("FILTERED idle keepalive times out and releases the slot without recycling the worker")

    if run_case(fpm, "keepalive_rejected_listener"):
        print("PASS rejected listener connection does not evict an idle keepalive")
    else:
        print("FILTERED rejected listener connection does not evict an idle keepalive")

    if run_case(fpm, "management_flood"):
        print("PASS GET_VALUES flood yields to listener admission")
    else:
        print("FILTERED GET_VALUES flood yields to listener admission")

    if run_case(fpm, "nonkeepalive_halfopen"):
        print("PASS non-keepalive completion releases worker before peer write-side EOF")
    else:
        print("FILTERED non-keepalive completion releases worker before peer write-side EOF")

    if run_case(fpm, "initial_data_timeout"):
        print("PASS silent initial FastCGI connection times out and pending request runs")
    else:
        print("FILTERED silent initial FastCGI connection times out and pending request runs")

    if run_case(fpm, "slow_frame_timeout"):
        print("PASS absolute FastCGI frame deadline stops slow-trickle client and dispatches pending request")
    else:
        print("FILTERED absolute FastCGI frame deadline stops slow-trickle client and dispatches pending request")

    if run_case(fpm, "pending"):
        print("PASS bounded pending transports drain FIFO without changing active scoreboard")
    else:
        print("FILTERED bounded pending transports drain FIFO without changing active scoreboard")

    if run_case(fpm, "pending_disconnect"):
        print("PASS disconnected pending transport is cleaned up and FIFO dispatch continues")
    else:
        print("FILTERED disconnected pending transport is cleaned up and FIFO dispatch continues")

    if run_case(fpm, "pending_sigquit"):
        print("PASS SIGQUIT drains pending transports and preserves the active response")
    else:
        print("FILTERED SIGQUIT drains pending transports and preserves the active response")

    if run_case(fpm, "pending_max_requests", max_requests=1):
        print("PASS max_requests resolves pending transports before worker recycling")
    else:
        print("FILTERED max_requests resolves pending transports before worker recycling")

    if run_case(fpm, "pending_churn"):
        print("PASS repeated pending saturation drains sockets and preserves request accounting")
    else:
        print("FILTERED repeated pending saturation drains sockets and preserves request accounting")

    if run_case(fpm, "status_sidecar_trim", max_children=4):
        print("PASS status child unmaps the shared application trace arena and still serves status")
    else:
        print("FILTERED status child unmaps the shared application trace arena and still serves status")

    if run_case(fpm, "request_cpu_status"):
        print("PASS request-slot CPU utilization remains keyed through shutdown then clears")
    else:
        print("FILTERED request-slot CPU utilization remains keyed through shutdown then clears")

    if run_case(fpm, "trace_safe_point", max_children=4):
        print("PASS four workers retain only their own trace sidecar slot")
    else:
        print("FILTERED four workers retain only their own trace sidecar slot")

    if run_case(fpm, "cooperative_body_read"):
        print("PASS cooperative timeout wakes an incomplete FastCGI body read and preserves worker")
    else:
        print("FILTERED cooperative timeout wakes an incomplete FastCGI body read and preserves worker")

    if run_case(fpm, "keyed_timeout"):
        print("PASS opt-in yielding request terminate runs shutdown/destructor cleanup and preserves worker")
    else:
        print("FILTERED opt-in yielding request terminate runs shutdown/destructor cleanup and preserves worker")

    if run_case(fpm, "keyed_timeout_shutdown_exception"):
        print("PASS shutdown handler exception is handled and worker remains reusable after cooperative terminate")
    else:
        print("FILTERED shutdown handler exception is handled and worker remains reusable after cooperative terminate")

    if run_case(fpm, "keyed_timeout_destructor_exception"):
        print("PASS destructor exception is handled and worker remains reusable after cooperative terminate")
    else:
        print("FILTERED destructor exception is handled and worker remains reusable after cooperative terminate")

    prefix = os.path.dirname(os.path.dirname(fpm))
    php = os.path.join(prefix, "bin", "php")
    zend_test_modules = glob.glob(os.path.join(prefix, "lib", "php", "extensions", "*", "zend_test.so"))
    zend_test_ready = any(
        subprocess.run(
            [php, "-n", "-d", f"extension={module}", "-r", "exit(function_exists('zend_test_catch_bailout') ? 0 : 1);"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=5,
        ).returncode == 0
        for module in zend_test_modules
    )
    if zend_test_ready:
        if run_case(fpm, "keyed_timeout_observer_bailout"):
            print("PASS observer bailout during request shutdown fails closed and recycles the worker")
        else:
            print("FILTERED observer bailout during request shutdown fails closed and recycles the worker")

        if run_case(fpm, "keyed_timeout_extension_catch"):
            print("PASS documents extension-caught bailout: PHP continues and worker remains reusable")
        else:
            print("FILTERED documents extension-caught bailout: PHP continues and worker remains reusable")
    else:
        print("SKIP zend_test fault-injection cases: build php-fpm with --enable-zend-test=shared")

    if run_case(fpm, "keyed_timeout_max_requests", max_requests=1):
        print("PASS pm.max_requests recycles worker after a cooperatively terminated request")
    else:
        print("FILTERED pm.max_requests recycles worker after a cooperatively terminated request")

    if run_case(fpm, "keyed_timeout_default"):
        print("PASS cooperative terminate remains opt-in and default timeout still recycles worker")
    else:
        print("FILTERED cooperative terminate remains opt-in and default timeout still recycles worker")

    if run_case(fpm, "keyed_timeout_cpu", max_children=2):
        print("PASS CPU-bound fallback preserves sibling service, replaces failed worker, and serves follow-up")
    else:
        print("FILTERED CPU-bound fallback preserves sibling service, replaces failed worker, and serves follow-up")

    if run_case(fpm, "keyed_timeout_cpu_zero", max_children=2):
        print("PASS zero-grace CPU-bound fallback preserves sibling service and restores pool capacity")
    else:
        print("FILTERED zero-grace CPU-bound fallback preserves sibling service and restores pool capacity")

    if run_case(fpm, "keyed_timeout_finished"):
        print("PASS track_finished timeout remains worker-level during PHP shutdown")
    else:
        print("FILTERED track_finished timeout remains worker-level during PHP shutdown")

    if run_case(fpm, "fastcgi_finished_lifecycle"):
        print("PASS fastcgi_finish_request keeps PHP continuation slot until shutdown then clears it")
    else:
        print("FILTERED fastcgi_finish_request keeps PHP continuation slot until shutdown then clears it")

    if run_case(fpm, "fastcgi_finished_lifecycle"):
        print("PASS fastcgi_finish_request keeps its request slot through PHP shutdown and then clears it")
    else:
        print("FILTERED fastcgi_finish_request keeps its request slot through PHP shutdown and then clears it")

    if run_case(fpm, "keyed_timeout_fastcgi_finished"):
        print("PASS track_finished timeout kills worker after fastcgi_finish_request while retaining slot")
    else:
        print("FILTERED track_finished timeout kills worker after fastcgi_finish_request while retaining slot")

    if run_case(fpm, "keyed_timeout_prebegin"):
        print("PASS pre-BEGIN terminate timeout retains legacy fallback without allocating a request slot")
    else:
        print("FILTERED pre-BEGIN terminate timeout retains legacy fallback without allocating a request slot")

    if run_case(fpm, "keyed_slowlog_parallel"):
        print("PASS two workers produce distinct keyed safe-point slowlog snapshots concurrently")
    else:
        print("FILTERED two workers produce distinct keyed safe-point slowlog snapshots concurrently")

    if run_case(fpm, "keyed_slowlog"):
        print("PASS slowlog timeout uses keyed request generations across keepalive reuse")
    else:
        print("FILTERED slowlog timeout uses keyed request generations across keepalive reuse")

    if run_case(fpm, "keyed_slowlog_zero_grace"):
        print("PASS zero slowlog trace grace uses remote owner context for ptrace fallback")
    else:
        print("FILTERED zero slowlog trace grace uses remote owner context for ptrace fallback")


    if run_case(fpm, "scoreboard"):
        print("PASS scoreboard edges for accept, partial, management, invalid, and valid BEGIN requests")
    else:
        print("FILTERED scoreboard edges for accept, partial, management, invalid, and valid BEGIN requests")

    if run_case(fpm, "keyreuse"):
        print("PASS keyed scoreboard request slots isolate and recycle keepalive requests")
    else:
        print("FILTERED keyed scoreboard request slots isolate and recycle keepalive requests")

    if run_case(fpm, "keyreuse_snapshot"):
        print("PASS safe-point snapshot status is cleared and generation-bound across keepalive reuse")
    else:
        print("FILTERED safe-point snapshot status is cleared and generation-bound across keepalive reuse")


if __name__ == "__main__":
    main()
