#!/usr/bin/env python3
"""链路一致性测试：同一个 FPM worker 里两个请求（用户 A、B）并发，各自经历 MySQL / Redis / 让出点，
读回的必须始终是自己的连接与状态。

用法:
  PHP86=/data/app/php86 MYSQL_HOST=... MYSQL_USER=... MYSQL_PASS=... [MYSQL_DB=...] \
  REDIS_HOST=127.0.0.1 REDIS_PORT=6379 [REDIS_EXT=/path/redis.so] python3 phpcotest/test_chain_identity.py

- 只用会话级状态（MySQL 用户变量、CONNECTION_ID()；Redis CLIENT SETNAME / SELECT / CLIENT ID）和一个带 15 秒过期
  时间的唯一键，不写业务表；不要对 phpredis 自带的 tests/ 目录跑 run-tests（会清库）。
- REDIS_EXT 指向 phpredis 的 redis.so 时，额外跑 phpredis 阶段（阻塞的 BRPOP 必须让出，且连接状态不串）。
"""
import asyncio
import json
import os
import pathlib
import re
import socket
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from fcgi_client import request  # noqa: E402

PREFIX = os.environ.get("PHP86", "/data/app/php86")
FPM = os.path.join(PREFIX, "sbin", "php-fpm")
WORK = pathlib.Path(os.environ.get("CHAIN_WORK_DIR", "/tmp/phpco_chain_identity"))
_MYSQL_DB = os.environ.get("MYSQL_DB")
MYSQL_DSN = os.environ.get("MYSQL_DSN") or (
    "mysql:host=%s;charset=utf8mb4" % os.environ.get("MYSQL_HOST", "127.0.0.1") + (";dbname=" + _MYSQL_DB if _MYSQL_DB else ""))
MYSQL_USER = os.environ.get("MYSQL_USER", "")
MYSQL_PASS = os.environ.get("MYSQL_PASS", "")
REDIS = "%s:%d" % (os.environ.get("REDIS_HOST", "127.0.0.1"), int(os.environ.get("REDIS_PORT", "6379")))
REDIS_EXT = os.environ.get("REDIS_EXT", "")

# 原生 PDO + 裸 Redis 协议（走 PHP stream）
SCRIPT_PDO = r'''<?php
$user = $_GET['u'];
function redis_cmd($s, ...$parts) { $out = ''; foreach ($parts as $p) { $out .= '$' . strlen($p) . "\r\n" . $p . "\r\n"; }
  fwrite($s, '*' . count($parts) . "\r\n" . $out); $line = fgets($s); $t = $line[0]; $line = substr($line, 1);
  if ($t === '-' || $t === '!') { throw new RuntimeException('redis: ' . trim($line)); }
  if ($t === '$') { $n = (int)$line; return $n < 0 ? null : stream_get_contents($s, $n + 2); }
  return trim($line); }
function info_field($info, $name) { foreach (explode(' ', trim($info)) as $f) { [$k, $v] = array_pad(explode('=', $f, 2), 2, ''); if ($k === $name) return $v; } return null; }
$opt = [PDO::ATTR_ERRMODE => PDO::ERRMODE_EXCEPTION, PDO::ATTR_TIMEOUT => 5, PDO::ATTR_PERSISTENT => ($_GET['persist'] ?? '1') === '1'];
$db = new PDO(getenv('CHAIN_MYSQL_DSN'), getenv('CHAIN_MYSQL_USER'), getenv('CHAIN_MYSQL_PASS'), $opt);
$db->exec("SET @chain = '" . $user . "'");
$cid1 = (int)$db->query("SELECT CONNECTION_ID()")->fetchColumn();
$r = stream_socket_client('tcp://' . getenv('CHAIN_REDIS')); stream_set_timeout($r, 3);
redis_cmd($r, 'CLIENT', 'SETNAME', 'chain-' . $user);            // 连接级状态
redis_cmd($r, 'SELECT', $user === 'A' ? '1' : '2');                // 连接级：逻辑库号
$key = 'phpco_chain_' . getmypid() . '_' . $user; redis_cmd($r, 'SETEX', $key, '15', $user);
$db->query("SELECT SLEEP(0.4)")->fetchColumn();                    // 让出点：另一请求在此期间执行
usleep(50000);
$cid2 = (int)$db->query("SELECT CONNECTION_ID()")->fetchColumn();
$chain = $db->query("SELECT @chain")->fetchColumn();
$list = redis_cmd($r, 'CLIENT', 'LIST'); $rid = redis_cmd($r, 'CLIENT', 'ID');   // Redis 5 没有 CLIENT INFO
$db_field = null; foreach (explode("\n", (string) $list) as $line) { if (preg_match('/\bid=' . preg_quote((string) $rid, '/') . '\b/', $line)) { $db_field = info_field($line, 'db'); } }
$own = trim((string) redis_cmd($r, 'GET', $key));
$other = redis_cmd($r, 'GET', 'phpco_chain_' . getmypid() . '_' . ($user === 'A' ? 'B' : 'A'));
echo json_encode(['user' => $user, 'pid' => getmypid(), 'conn' => ['id1' => $cid1, 'id2' => $cid2, 'state' => $chain],
  'redis' => ['name' => trim((string) redis_cmd($r, 'CLIENT', 'GETNAME')), 'db' => $db_field, 'own' => $own, 'other' => $other === null ? null : trim($other)],
  'blocked_ms' => 0], JSON_UNESCAPED_SLASHES);
'''

# phpredis 扩展：A 的 BRPOP 必须让出（B 在同一 worker 内完成），连接状态不串
SCRIPT_PHPREDIS = r'''<?php
$user = $_GET['u'];
try {
  [$host, $port] = explode(':', getenv('CHAIN_REDIS'));
  $persist = ($_GET['persist'] ?? '1') === '1';
  $r = new Redis();
  $persist ? $r->pconnect($host, (int) $port, 3) : $r->connect($host, (int) $port, 3);
  $r->client('SETNAME', 'chain-' . $user);
  $r->select($user === 'A' ? 1 : 2);
  $id1 = (int) $r->client('ID');
  $key = 'phpco_chain_' . getmypid() . '_' . $user; $r->setex($key, 15, $user);
  $blocked = 0;
  if ($user === 'A') { $t = microtime(true); $v = $r->brpop(['phpco_chain_brpop_missing_' . getmypid()], 1); $blocked = (int) ((microtime(true) - $t) * 1000); if ($v !== false && $v !== null && $v !== []) { throw new RuntimeException('unexpected value'); } }
  else { usleep(300000); }
  $id2 = (int) $r->client('ID');
  $db_field = null; $list = $r->client('LIST');   // phpredis 把每行解析成关联数组
  foreach (is_array($list) ? $list : explode("\n", (string) $list) as $line) {
    if (is_array($line)) { if ((int) ($line['id'] ?? -1) === $id2) { $db_field = (string) ($line['db'] ?? ''); } }
    elseif (preg_match('/\bid=' . $id2 . '\b/', $line) && preg_match('/\bdb=(\d+)/', $line, $m)) { $db_field = $m[1]; }
  }
  $other = $r->get('phpco_chain_' . getmypid() . '_' . ($user === 'A' ? 'B' : 'A'));
  echo json_encode(['user' => $user, 'pid' => getmypid(), 'conn' => ['id1' => $id1, 'id2' => $id2, 'state' => trim((string) $r->client('GETNAME')) === 'chain-' . $user ? $user : 'mixed'],
    'redis' => ['name' => (string) $r->client('GETNAME'), 'db' => $db_field, 'own' => (string) $r->get($key), 'other' => $other === false || $other === null ? null : (string) $other],
    'blocked_ms' => $blocked], JSON_UNESCAPED_SLASHES);
} catch (Throwable $e) { echo json_encode(['user' => $user, 'error' => $e->getMessage()]); }
'''


def reserve_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


async def run(label, tag, pool_extra, persist, rounds, script_text, fpm_args=(), expect_overlap=True, expect_block=False):
    WORK.mkdir(parents=True, exist_ok=True)
    script = WORK / f"{tag}.php"
    script.write_text(script_text)
    port = reserve_port()
    log, cfg = WORK / f"{tag}.log", WORK / f"{tag}.conf"
    if log.exists():
        log.unlink()
    cfg.write_text(
        f"[global]\nerror_log = {log}\n[www]\nlisten = 127.0.0.1:{port}\nuser = nobody\npm = static\npm.max_children = 1\n"
        f"{pool_extra}env[CHAIN_MYSQL_DSN] = \"{MYSQL_DSN}\"\nenv[CHAIN_MYSQL_USER] = \"{MYSQL_USER}\"\n"
        f"env[CHAIN_MYSQL_PASS] = \"{MYSQL_PASS}\"\nenv[CHAIN_REDIS] = \"{REDIS}\"\n")
    proc = subprocess.Popen([FPM, "-n", "-F", "-y", str(cfg), *fpm_args], stdout=subprocess.DEVNULL,
                            stderr=open(WORK / f"{tag}.err", "w"))
    failures = 0
    try:
        for _ in range(300):
            if proc.poll() is not None:
                raise SystemExit(f"FPM exited: {log.read_text()[-400:] if log.exists() else 'no log'}")
            if log.exists() and "ready to handle connections" in log.read_text():
                break
            await asyncio.sleep(0.03)
        for i in range(rounds):
            t0 = time.monotonic()
            results = await asyncio.gather(*[
                request("127.0.0.1", port, str(script), f"u={u}&persist={persist}", timeout=15) for u in ("A", "B")])
            wall = time.monotonic() - t0
            rows = []
            for (el, status, body, err), u in zip(results, ("A", "B")):
                if status != 200 or err:
                    print(f"  [{label}] round {i}: 请求 {u} 失败 rc={status} err={err} body={body[:200]!r}")
                    failures += 1
                    continue
                try:
                    rows.append(json.loads(body))
                except ValueError:
                    print(f"  [{label}] round {i}: 请求 {u} 返回非 JSON: {body[:300]!r}")
                    failures += 1
                    continue
            if len(rows) == 2:
                a, b = (rows[0], rows[1]) if rows[0]["user"] == "A" else (rows[1], rows[0])
                checks = []
                if "error" in a or "error" in b:
                    checks.append(("两个请求都无异常", False))
                else:
                    for x in (a, b):
                        u = x["user"]
                        checks.append((f"{u}: 连接 ID 前后一致", x["conn"]["id1"] == x["conn"]["id2"]))
                        checks.append((f"{u}: 连接状态是自己写的", x["conn"]["state"] == u))
                        checks.append((f"{u}: Redis 连接名是自己的", x["redis"]["name"] == f"chain-{u}"))
                        checks.append((f"{u}: Redis 逻辑库是自己的", x["redis"]["db"] == ("1" if u == "A" else "2")))
                        checks.append((f"{u}: 读到自己的键", x["redis"]["own"] == u))
                        checks.append((f"{u}: 读不到对方的键", x["redis"]["other"] is None))
                    checks.append(("A、B 不共用同一条后端连接", a["conn"]["id1"] != b["conn"]["id1"]))
                    checks.append(("A、B 在同一 worker", a["pid"] == b["pid"]))
                    if expect_overlap:
                        checks.append(("两个请求重叠执行（耗时明显小于串行）", wall < (0.75 if not expect_block else 1.6)))
                    if expect_block:
                        checks.append((f"A 的阻塞调用确实等待了（{a['blocked_ms']} ms）", 900 <= a["blocked_ms"] <= 1600))
                        checks.append(("B 在 A 阻塞期间完成", b["blocked_ms"] == 0 and wall < 1.6))
                bad = [name for name, ok in checks if not ok]
                failures += len(bad)
                if "error" in a or "error" in b:
                    print(f"  [{label}] round {i}: FAIL 请求内异常: A={a.get('error')} B={b.get('error')}")
                else:
                    print(f"  [{label}] round {i}: {'PASS' if not bad else 'FAIL ' + '; '.join(bad)} "
                          f"(pid {a['pid']}, 连接 {a['conn']['id1']}/{b['conn']['id1']}, A/B 并发耗时 {wall:.2f}s)")
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(5)
            except subprocess.TimeoutExpired:
                proc.kill()
    return failures


async def main():
    print(f"MySQL: {MYSQL_DSN} 用户 {MYSQL_USER}; Redis: {REDIS}; FPM: {FPM}; phpredis: {REDIS_EXT or '未提供'}")
    total = 0
    total += await run("PDO + 裸 Redis 协议，max_coroutines=2，持久连接", "pdo-c2-persist", "pm.max_coroutines = 2\n", "1", 3, SCRIPT_PDO)
    total += await run("PDO + 裸 Redis 协议，max_coroutines=2，非持久连接", "pdo-c2-nopersist", "pm.max_coroutines = 2\n", "0", 3, SCRIPT_PDO)
    total += await run("PDO + 裸 Redis 协议，max_coroutines=1（串行对照）", "pdo-c1-persist", "pm.max_coroutines = 1\n", "1", 2, SCRIPT_PDO,
                       expect_overlap=False)
    if REDIS_EXT:
        args = ("-d", f"extension={REDIS_EXT}")
        total += await run("phpredis BRPOP 阻塞，max_coroutines=2，持久连接", "redis-c2-persist", "pm.max_coroutines = 2\n", "1", 3,
                           SCRIPT_PHPREDIS, args, expect_block=True)
        total += await run("phpredis BRPOP 阻塞，max_coroutines=2，非持久连接", "redis-c2-nopersist", "pm.max_coroutines = 2\n", "0", 3,
                           SCRIPT_PHPREDIS, args, expect_block=True)
    print(f"结果: {'PASS' if total == 0 else 'FAIL'}（失败断言 {total} 个）")
    raise SystemExit(0 if total == 0 else 1)


asyncio.run(main())
