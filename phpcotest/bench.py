#!/usr/bin/env python3
"""phpcotest 压测驱动：启动被测 FPM 与上游，按矩阵跑 case，输出 JSON 结果。

用法:
  bench.py --php-prefix <安装前缀> --label <标签> [--out results/xxx.json]
           [--workers 1] [--coroutines N] [--quick] [--cases a,b,c]

  --label       结果文件里的标识，例如 baseline-zts 或 co-c64
  --workers     pm.max_children（原版与协程版都用同一个值，才可比）
  --coroutines  仅协程版：写入 pm.max_coroutines；原版不支持该指令，传 0 即不写
  --quick       减少样本量，用于冒烟

指标:
  total   整批请求墙钟耗时
  rps     完成请求数 / 墙钟耗时
  p50/p95/p99/max  单请求延迟(ms)
  ok/err  成功数 / 失败数（HTTP 非 200、超时、连接错误都计失败）
  peak_up 上游实际观测到的峰值并发连接数（独立于客户端，证明请求确实重叠）
  rss_mb  压测期间 FPM 全部进程 RSS 峰值（MB）
  cpu_s   压测期间 FPM 全部进程消耗的 CPU 秒（utime+stime）
"""
import argparse
import asyncio
import json
import os
import platform
import signal
import subprocess
import sys
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fcgi_client import request  # noqa: E402

CASES_DIR = os.path.join(HERE, "cases")
RUN_DIR = "/tmp/phpco_run"
FPM_PORT = 19100
UP_PORT = int(os.environ.get("PHPCOTEST_UP_PORT", 18766))  # 环境变量可改，避免与本机其它服务冲突
CLK = os.sysconf("SC_CLK_TCK")


def pct(xs, p):
    if not xs:
        return 0.0
    xs = sorted(xs)
    return xs[min(len(xs) - 1, int(round(p / 100.0 * (len(xs) - 1))))]


def fpm_pids(master):
    out = subprocess.run(["pgrep", "-P", str(master)], capture_output=True, text=True).stdout.split()
    return [master] + [int(x) for x in out]


def proc_stat(pid):
    try:
        with open("/proc/%d/stat" % pid) as f:
            s = f.read().rsplit(")", 1)[1].split()
        cpu = (int(s[11]) + int(s[12])) / CLK
        with open("/proc/%d/status" % pid) as f:
            rss = next((int(l.split()[1]) for l in f if l.startswith("VmRSS")), 0) / 1024.0
        return cpu, rss
    except Exception:
        return 0.0, 0.0


def sample(master):
    cpu = rss = 0.0
    for p in fpm_pids(master):
        c, r = proc_stat(p)
        cpu += c
        rss += r
    return cpu, rss


def up_stats():
    try:
        return json.loads(urllib.request.urlopen("http://127.0.0.1:%d/stats" % UP_PORT, timeout=5).read())
    except Exception:
        return {"peak": -1, "total": -1}


def write_conf(args):
    os.makedirs(RUN_DIR, exist_ok=True)
    co = "pm.max_coroutines = %d\n" % args.coroutines if args.coroutines else ""
    conf = """[global]
pid = {r}/fpm.pid
error_log = {r}/fpm.log
daemonize = yes
rlimit_files = 65535
[www]
user = root
group = root
listen = 127.0.0.1:{port}
listen.backlog = 4096
pm = static
pm.max_children = {w}
{co}catch_workers_output = yes
clear_env = no
php_admin_value[error_log] = {r}/php_err.log
php_flag[display_errors] = off
php_admin_value[opcache.enable] = 0
env[UPSTREAM_PORT] = {up}
env[SESSION_DIR] = {r}/sess
""".format(r=RUN_DIR, port=FPM_PORT, w=args.workers, co=co, up=UP_PORT)
    path = os.path.join(RUN_DIR, "fpm.conf")
    with open(path, "w") as f:
        f.write(conf)
    return path


def cleanup_stale():
    """启动前清理上一轮遗留的、占用本驱动端口的进程（仅限 upstream.py 与使用本配置的 php-fpm）。"""
    me = os.getpid()
    out = subprocess.run(["ps", "-eo", "pid,args"], capture_output=True, text=True).stdout.splitlines()
    victims = []
    for line in out[1:]:
        pid_s, _, cmd = line.strip().partition(" ")
        pid = int(pid_s)
        if pid == me:
            continue
        if "upstream.py" in cmd and str(UP_PORT) in cmd:
            victims.append((pid, signal.SIGTERM))
        elif "php-fpm: master process" in cmd and RUN_DIR in cmd:
            victims.append((pid, signal.SIGQUIT))
    for pid, sig in victims:
        try:
            os.kill(pid, sig)
        except OSError:
            pass
    for _ in range(50):
        left = [p for p, _ in victims if os.path.exists("/proc/%d" % p)]
        if not left:
            break
        time.sleep(0.1)


def start(args):
    cleanup_stale()
    up = subprocess.Popen([sys.executable, os.path.join(HERE, "upstream.py"), str(UP_PORT)],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for _ in range(50):
        try:
            urllib.request.urlopen("http://127.0.0.1:%d/ping" % UP_PORT, timeout=1)
            break
        except Exception:
            time.sleep(0.1)
    conf = write_conf(args)
    for stale in ("fpm.log", "php_err.log"):
        try:
            os.remove(os.path.join(RUN_DIR, stale))
        except OSError:
            pass
    fpm = os.path.join(args.php_prefix, "sbin", "php-fpm")
    r = subprocess.run([fpm, "-R", "-y", conf, "-c", "/dev/null"], capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("FPM 启动失败: " + r.stdout + r.stderr)
    for _ in range(50):
        if os.path.exists(os.path.join(RUN_DIR, "fpm.pid")):
            break
        time.sleep(0.1)
    master = int(open(os.path.join(RUN_DIR, "fpm.pid")).read())
    time.sleep(0.5)
    return up, master


def stop(up, master):
    for pid, sig in ((master, signal.SIGQUIT),):
        try:
            os.kill(pid, sig)
        except OSError:
            pass
    for _ in range(100):
        try:
            os.kill(master, 0)
            time.sleep(0.1)
        except OSError:
            break
    up.terminate()
    try:
        up.wait(3)
    except Exception:
        up.kill()


async def run_batch(script, query, n, concurrency, timeout, extra_queries=None):
    sem = asyncio.Semaphore(concurrency)
    res = []

    async def one(i):
        async with sem:
            q = extra_queries(i) if extra_queries else query
            res.append(await request("127.0.0.1", FPM_PORT, os.path.join(CASES_DIR, script), q, timeout))

    t0 = time.perf_counter()
    await asyncio.gather(*[one(i) for i in range(n)])
    return time.perf_counter() - t0, res


def summarize(wall, res, check=None):
    lat = [r[0] * 1000 for r in res if r[3] is None and r[1] == 200]
    ok = len(lat)
    errs = {}
    for r in res:
        if r[3] is not None:
            errs[r[3].split(":")[0]] = errs.get(r[3].split(":")[0], 0) + 1
        elif r[1] != 200:
            errs["HTTP%d" % r[1]] = errs.get("HTTP%d" % r[1], 0) + 1
    bad_body = 0
    if check:
        for r in res:
            if r[3] is None and r[1] == 200 and not check(r[2]):
                bad_body += 1
    return {
        "n": len(res), "ok": ok, "err": len(res) - ok, "errs": errs, "bad_body": bad_body,
        "total_s": round(wall, 3), "rps": round(ok / wall, 1) if wall > 0 else 0,
        "p50": round(pct(lat, 50), 1), "p95": round(pct(lat, 95), 1),
        "p99": round(pct(lat, 99), 1), "max": round(max(lat), 1) if lat else 0,
    }


def jbody_ok(key, val=None):
    def f(b):
        try:
            d = json.loads(b)
            return key in d and (val is None or d[key] == val)
        except Exception:
            return False
    return f


def matrix(quick):
    k = 0.4 if quick else 1.0
    n = lambda x: max(4, int(x * k))
    # (名称, 脚本, 查询串, 请求数, 并发度, 说明, 校验函数, 单请求理论最短ms)
    return [
        ("sleep_c1",    "sleep.php",       "ms=200", n(8),   1,   "sleep 200ms，并发 1（单请求延迟基线）",    jbody_ok("case", "sleep"), 200),
        ("sleep_c8",    "sleep.php",       "ms=200", n(16),  8,   "sleep 200ms，并发 8",                       jbody_ok("case", "sleep"), 200),
        ("sleep_c64",   "sleep.php",       "ms=200", n(128), 64,  "sleep 200ms，并发 64",                      jbody_ok("case", "sleep"), 200),
        ("curl_c1",     "curl.php",        "ms=200", n(8),   1,   "curl 上游 200ms，并发 1",                   jbody_ok("bytes", 2048), 200),
        ("curl_c8",     "curl.php",        "ms=200", n(16),  8,   "curl 上游 200ms，并发 8",                   jbody_ok("bytes", 2048), 200),
        ("curl_c64",    "curl.php",        "ms=200", n(128), 64,  "curl 上游 200ms，并发 64",                  jbody_ok("bytes", 2048), 200),
        ("curl_c256",   "curl.php",        "ms=200", n(512), 256, "curl 上游 200ms，并发 256",                 jbody_ok("bytes", 2048), 200),
        ("stream_c64",  "http_stream.php", "ms=200", n(128), 64,  "file_get_contents 200ms，并发 64",          jbody_ok("bytes", 2048), 200),
        ("fsock_c64",   "fsock.php",       "ms=200", n(128), 64,  "fsockopen 200ms，并发 64",                  jbody_ok("bytes", 2134), 200),
        ("multi_c32",   "multi_io.php",    "ms=100", n(64),  32,  "单请求串行 3 次 curl(各100ms)，并发 32",     jbody_ok("calls", 3), 300),
        ("mixed_c64",   "mixed.php",       "ms=100", n(128), 64,  "CPU 约16ms + IO 100ms，并发 64",            jbody_ok("case", "mixed"), 116),
        ("cpu_c1",      "cpu.php",         "",       n(40),  1,   "纯 CPU 约16ms，并发 1",                     jbody_ok("case", "cpu"), 16),
        ("cpu_c64",     "cpu.php",         "",       n(256), 64,  "纯 CPU 约16ms，并发 64（对照：不应退化）",   jbody_ok("case", "cpu"), 16),
        ("session_same","session.php",     "sid=shared&hold=50", n(16), 8, "同 sid 持锁 50ms，并发 8（死锁探针）", jbody_ok("case", "session"), 50),
        ("session_diff","session.php",     "",       n(64),  32,  "不同 sid 持锁 50ms，并发 32",               jbody_ok("case", "session"), 50),
        ("dns_c32",     "dns.php",         "ms=100", n(64),  32,  "按主机名连接 100ms，并发 32（DNS 代价）",    jbody_ok("case", "dns"), 100),
        ("isolation",   "isolation.php",   "",       n(128), 64,  "全局状态隔离校验，并发 64",                 None, 100),
        ("fatal_mix",   "fatal.php",       "",       n(16),  8,   "致命错误请求混入，存活性",                  None, 0),
    ]


async def run_case(c, quick):
    name, script, query, n, conc, desc, check, floor = c
    timeout = 45.0
    extra = None
    if name == "session_diff":
        extra = lambda i: "sid=u%d&hold=50" % i
    if name == "isolation":
        extra = lambda i: "id=%d&ms=100" % i
    if name == "fatal_mix":
        modes = ["exception", "fatal", "exit"]
        extra = lambda i: "mode=" + modes[i % 3]
    up_stats()  # 重置峰值
    wall, res = await run_batch(script, query, n, conc, timeout, extra)
    s = summarize(wall, res, check)
    if name == "isolation":
        bad = 0
        for r in res:
            try:
                if not json.loads(r[2]).get("ok"):
                    bad += 1
            except Exception:
                bad += 1
        s["isolation_violations"] = bad
    if name == "fatal_mix":
        s["note"] = "错误请求预期失败；关注 worker 是否存活"
    us = up_stats()
    s["peak_up"] = us["peak"]
    s["name"], s["desc"], s["conc"], s["floor_ms"] = name, desc, conc, floor
    return s


async def main_async(args, master):
    cases = matrix(args.quick)
    if args.cases:
        want = set(args.cases.split(","))
        cases = [c for c in cases if c[0] in want]
    # 预热
    await run_batch("cpu.php", "", 8, 2, 30)
    out = []
    for c in cases:
        c0, _ = sample(master)
        peak_rss = 0.0
        stop_flag = False

        async def watch():
            nonlocal peak_rss
            while not stop_flag:
                peak_rss = max(peak_rss, sample(master)[1])
                await asyncio.sleep(0.1)

        w = asyncio.create_task(watch())
        s = await run_case(c, args.quick)
        stop_flag = True
        await w
        c1, rss = sample(master)
        s["cpu_s"] = round(c1 - c0, 3)
        s["rss_mb"] = round(max(peak_rss, rss), 1)
        # 存活性：压测后再发一个简单请求
        probe = await request("127.0.0.1", FPM_PORT, os.path.join(CASES_DIR, "cpu.php"), "", 15)
        s["alive_after"] = probe[3] is None and probe[1] == 200
        out.append(s)
        print("%-14s n=%-4d c=%-3d ok=%-4d err=%-3d total=%7.2fs rps=%7.1f p50=%7.1f p95=%7.1f p99=%7.1f peak_up=%-4s rss=%6.1fMB cpu=%6.2fs %s" % (
            s["name"], s["n"], s["conc"], s["ok"], s["err"], s["total_s"], s["rps"], s["p50"], s["p95"], s["p99"],
            s["peak_up"], s["rss_mb"], s["cpu_s"], "" if s["alive_after"] else "[FPM 无响应]"), flush=True)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--php-prefix", required=True)
    ap.add_argument("--label", required=True)
    ap.add_argument("--out")
    ap.add_argument("--workers", type=int, default=1)
    ap.add_argument("--coroutines", type=int, default=0)
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--cases")
    args = ap.parse_args()

    os.makedirs(RUN_DIR, exist_ok=True)
    ver = subprocess.run([os.path.join(args.php_prefix, "bin", "php"), "-r",
                          "echo PHP_VERSION,' zts=',PHP_ZTS;"], capture_output=True, text=True).stdout
    up, master = start(args)
    t0 = time.time()
    try:
        results = asyncio.run(main_async(args, master))
    finally:
        stop(up, master)
    meta = {
        "label": args.label, "php": ver, "prefix": args.php_prefix, "workers": args.workers,
        "coroutines": args.coroutines, "quick": args.quick, "date": time.strftime("%Y-%m-%d %H:%M:%S"),
        "duration_s": round(time.time() - t0, 1), "kernel": platform.release(), "cpus": os.cpu_count(),
        "cpu_model": next((l.split(":", 1)[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name")), "?"),
    }
    doc = {"meta": meta, "results": results}
    if args.out:
        os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
        with open(args.out, "w") as f:
            json.dump(doc, f, ensure_ascii=False, indent=1)
        print("结果已写入", args.out)


if __name__ == "__main__":
    main()
