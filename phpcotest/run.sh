#!/bin/bash
# 一键：对给定 PHP 安装前缀跑完整矩阵并生成报告。
# 用法:
#   run.sh <PHP安装前缀> <标签> [--workers N] [--coroutines N] [--quick] [--vs <基线结果.json>]
# 例:
#   ./run.sh /sddata/DEV/php/build-orig-zts/inst baseline-zts-w1                    # 基线
#   ./run.sh /sddata/DEV/php/php860co co-w1-c2 --coroutines 2 --vs results/baseline-zts-w1.json   # 协程版并出对比
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
PREFIX=$1; LABEL=$2; shift 2
EXTRA=(); VS=""
while [ $# -gt 0 ]; do
  case "$1" in
    --vs) VS=$2; shift 2;;
    *) EXTRA+=("$1"); shift;;
  esac
done
[ -x "$PREFIX/sbin/php-fpm" ] || { echo "找不到 $PREFIX/sbin/php-fpm"; exit 2; }
mkdir -p "$HERE/results"
OUT="$HERE/results/$LABEL.json"
python3 "$HERE/bench.py" --php-prefix "$PREFIX" --label "$LABEL" --out "$OUT" "${EXTRA[@]+"${EXTRA[@]}"}"
if [ -n "$VS" ]; then
  python3 "$HERE/report.py" "$VS" "$OUT" --out "$HERE/results/REPORT_${LABEL}_vs_$(basename "$VS" .json).md"
else
  python3 "$HERE/report.py" "$OUT" --out "$HERE/results/REPORT_${LABEL}.md"
fi
