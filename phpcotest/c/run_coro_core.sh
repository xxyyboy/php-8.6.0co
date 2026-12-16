#!/bin/bash
# 编译并运行协程内核（main/coro）的 C 级测试。需要 ZTS + debug + --enable-coroutine + embed(shared)。
#   PREFIX=<安装前缀> ./run_coro_core.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
PREFIX=${PREFIX:-/sddata/DEV/php/build-co-dbg/inst}
OUT=${OUT:-/tmp/phpco_c}
DEPS=/sddata/DEV/php/build-deps
mkdir -p "$OUT"

INC="-I$PREFIX/include/php -I$PREFIX/include/php/main -I$PREFIX/include/php/TSRM -I$PREFIX/include/php/Zend -I$PREFIX/include/php/ext -I$PREFIX/include/php/sapi/embed"
gcc -g -O0 ${CORO_TEST_CFLAGS:-} -D_GNU_SOURCE $INC "$HERE/test_coro_core.c" -o "$OUT/test_coro_core" \
    -L"$PREFIX/lib" -lphp -lpthread -Wl,-rpath,"$PREFIX/lib" -Wl,-rpath,"$DEPS/lib" 2>&1 | grep -E "error|undefined" && exit 2

PASS=0; FAIL=0
ok()  { echo "  [PASS] $*"; PASS=$((PASS+1)); }
bad() { echo "  [FAIL] $*"; FAIL=$((FAIL+1)); }

timeout 120 "$OUT/test_coro_core" > "$OUT/coro.out" 2> "$OUT/coro.err"; RC=$?
grep -E "^==|\[FAIL\]|结果" "$OUT/coro.out"
echo "---- stderr ----"; head -20 "$OUT/coro.err"
echo
echo "################ 判定 ################"
[ $RC -eq 0 ] && ok "测试程序退出码 0" || bad "测试程序退出码 $RC"
grep -q "fails=0" "$OUT/coro.out" && ok "所有 CHECK 通过 ($(grep -c '\[PASS\]' "$OUT/coro.out") 项)" || bad "存在失败的 CHECK"
if grep -q -E "Freeing|memory leak|leaked" "$OUT/coro.out" "$OUT/coro.err"; then bad "检测到内存泄漏（debug 构建）"; else ok "无内存泄漏报告（debug 构建）"; fi
if grep -q -E "Segmentation|Assertion|corrupt|double free" "$OUT/coro.out" "$OUT/coro.err"; then bad "出现崩溃/断言/堆损坏"; else ok "无崩溃、断言或堆损坏"; fi
echo; echo "结果: PASS=$PASS FAIL=$FAIL"
[ $FAIL -eq 0 ]
