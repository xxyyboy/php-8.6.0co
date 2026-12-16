#!/bin/bash
# 编译并运行 tsrm_ctx_* 的 C 级测试。需要 ZTS + debug + embed(shared) 的构建，默认用 build-co-dbg。
#   PREFIX=<安装前缀> ./run_tsrm_ctx.sh
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
PREFIX=${PREFIX:-/sddata/DEV/php/build-co-dbg/inst}
OUT=${OUT:-/tmp/phpco_c}
DEPS=/sddata/DEV/php/build-deps
mkdir -p "$OUT"

INC="-I$PREFIX/include/php -I$PREFIX/include/php/main -I$PREFIX/include/php/TSRM -I$PREFIX/include/php/Zend -I$PREFIX/include/php/ext -I$PREFIX/include/php/sapi/embed"
gcc -g -O0 ${CORO_TEST_CFLAGS:-} -D_GNU_SOURCE $INC "$HERE/test_tsrm_ctx.c" -o "$OUT/test_tsrm_ctx" \
    -L"$PREFIX/lib" -lphp -lpthread -Wl,-rpath,"$PREFIX/lib" -Wl,-rpath,"$DEPS/lib" 2>&1 | grep -E "error|undefined" && exit 2

PASS=0; FAIL=0
ok()  { echo "  [PASS] $*"; PASS=$((PASS+1)); }
bad() { echo "  [FAIL] $*"; FAIL=$((FAIL+1)); }

echo "################ 正常运行 ################"
timeout 60 "$OUT/test_tsrm_ctx" > "$OUT/run.out" 2> "$OUT/run.err"; RC=$?
grep -E "^==|\[FAIL\]|结果" "$OUT/run.out"
echo "---- stderr ----"; head -20 "$OUT/run.err"
echo
echo "################ 判定 ################"
[ $RC -eq 0 ] && ok "测试程序退出码 0" || bad "测试程序退出码 $RC"
grep -q "fails=0" "$OUT/run.out" && ok "所有 CHECK 通过 ($(grep -c '\[PASS\]' "$OUT/run.out") 项)" || bad "存在失败的 CHECK"
if grep -q -E "Freeing|memory leak|leaked" "$OUT/run.out" "$OUT/run.err"; then bad "正常运行中检测到内存泄漏"; else ok "正常运行无内存泄漏报告（debug 构建）"; fi
if grep -q -E "Segmentation|Assertion|corrupt|double free" "$OUT/run.out" "$OUT/run.err"; then bad "出现崩溃/断言/堆损坏"; else ok "无崩溃、断言或堆损坏"; fi

echo
echo "################ 负对照：故意泄漏 321 字节，验证泄漏检测有效 ################"
TSRM_CTX_TEST_LEAK=1 timeout 60 "$OUT/test_tsrm_ctx" > "$OUT/leak.out" 2> "$OUT/leak.err"
if grep -q "321 bytes" "$OUT/leak.out" "$OUT/leak.err"; then
  ok "负对照中检测到泄漏（说明上面'无泄漏'的结论可信）"
else
  bad "负对照未检测到泄漏：泄漏检测在多上下文下不可靠"
fi

echo; echo "结果: PASS=$PASS FAIL=$FAIL"
[ $FAIL -eq 0 ]
