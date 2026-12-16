#!/bin/bash
# Build and run FastCGI request state, hook ownership, and raw transport tests.
# Requires the ZTS + debug + embed(shared) build; override PREFIX as needed.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
PREFIX=${PREFIX:-/sddata/DEV/php/build-co-dbg/inst}
DEPS=/sddata/DEV/php/build-deps
OUT=${OUT:-/tmp/phpco_c}
mkdir -p "$OUT"

INC="-I$ROOT/main -I$PREFIX/include/php -I$PREFIX/include/php/main -I$PREFIX/include/php/TSRM -I$PREFIX/include/php/Zend -I$PREFIX/include/php/ext -I$PREFIX/include/php/sapi/embed"
gcc -g -O0 ${CORO_TEST_CFLAGS:-} -D_GNU_SOURCE -DPHP_FCGI_TEST_ALLOCATOR $INC "$HERE/test_fastcgi_request.c" "$ROOT/main/fastcgi.c" \
    -o "$OUT/test_fastcgi_request" -L"$PREFIX/lib" -lphp -lpthread \
    -Wl,-rpath,"$PREFIX/lib" -Wl,-rpath,"$DEPS/lib"
timeout 20 "$OUT/test_fastcgi_request"
