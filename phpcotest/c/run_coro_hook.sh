#!/bin/bash
# 编译并运行 libc 劫持层（main/coro/coro_hook.c）的 C 级测试。
# 需要 ZTS + debug + --enable-coroutine + embed(shared)；本脚本独占管理上游并使用动态本地端口。
#   PREFIX=<安装前缀> bash run_coro_hook.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
PREFIX=${PREFIX:-/sddata/DEV/php/build-co-dbg-zendtest/inst}
OUT=${OUT:-/tmp/phpco_c}
DEPS=/sddata/DEV/php/build-deps
UP="$HERE/../upstream.py"
mkdir -p "$OUT"

INC="-I$HERE/../.. -I$PREFIX/include/php -I$PREFIX/include/php/main -I$PREFIX/include/php/TSRM -I$PREFIX/include/php/Zend -I$PREFIX/include/php/ext -I$PREFIX/include/php/sapi/embed"
if ! gcc -g -O0 ${CORO_TEST_CFLAGS:-} $INC "$HERE/test_coro_hook.c" -o "$OUT/test_coro_hook" \
    -L"$PREFIX/lib" -lphp -lpthread -ldl -Wl,--export-dynamic -Wl,-rpath,"$PREFIX/lib" -Wl,-rpath,"$DEPS/lib" > "$OUT/build.log" 2>&1; then
    cat "$OUT/build.log"
    exit 2
fi

UPID=
cleanup_upstream() {
    if [ -n "$UPID" ]; then
        kill "$UPID" 2>/dev/null || true
        wait "$UPID" 2>/dev/null || true
        UPID=
    fi
}
trap cleanup_upstream EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

PORT=$(python3 -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1]); s.close()') || exit 1
TLS_PORT=$(python3 -c 'import socket; s=socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1]); s.close()') || exit 1
python3 "$UP" "$PORT" "$TLS_PORT" > "$OUT/upstream.log" 2>&1 &
UPID=$!
UPSTREAM_READY=0
for i in $(seq 1 50); do
    if ! kill -0 "$UPID" 2>/dev/null; then
        break
    fi
    if grep -q "^READY $PORT$" "$OUT/upstream.log" \
        && grep -q "^TLS_READY $TLS_PORT$" "$OUT/upstream.log" \
        && python3 -c 'import sys, urllib.request; r=urllib.request.urlopen("http://127.0.0.1:" + sys.argv[1] + "/ping", timeout=1); raise SystemExit(0 if r.status == 200 and r.read() == b"pong" else 1)' "$PORT" \
        && kill -0 "$UPID" 2>/dev/null; then
        UPSTREAM_READY=1
        break
    fi
    sleep 0.1
done
if [ "$UPSTREAM_READY" -ne 1 ]; then
    echo "[FAIL] upstream failed to bind 127.0.0.1:$PORT or failed its /ping health check"
    cat "$OUT/upstream.log"
    exit 1
fi

PASS=0; FAIL=0
ok()  { echo "  [PASS] $*"; PASS=$((PASS+1)); }
bad() { echo "  [FAIL] $*"; FAIL=$((FAIL+1)); }

PHP_CORO_TEST_PORT="$PORT" PHP_CORO_TEST_TLS_PORT="$TLS_PORT" timeout 180 "$OUT/test_coro_hook" > "$OUT/hook.out" 2> "$OUT/hook.err"; RC=$?

grep -E "^==|\[FAIL\]|结果" "$OUT/hook.out"
echo "---- stderr ----"; head -20 "$OUT/hook.err"
echo
echo "################ 判定 ################"
[ $RC -eq 0 ] && ok "测试程序退出码 0" || bad "测试程序退出码 $RC"
grep -q "fails=0" "$OUT/hook.out" && ok "所有 CHECK 通过 ($(grep -c '\[PASS\]' "$OUT/hook.out") 项)" || bad "存在失败的 CHECK"
if grep -q -E "Freeing|memory leak|leaked" "$OUT/hook.out" "$OUT/hook.err"; then bad "检测到内存泄漏（debug 构建）"; else ok "无内存泄漏报告（debug 构建）"; fi
if grep -q -E "Segmentation|Assertion|corrupt|double free" "$OUT/hook.out" "$OUT/hook.err"; then bad "出现崩溃/断言/堆损坏"; else ok "无崩溃、断言或堆损坏"; fi
echo; echo "结果: PASS=$PASS FAIL=$FAIL"
[ $FAIL -eq 0 ]
