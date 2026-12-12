#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
node vendor/tools/make_flame_fixture.mjs "$tmp/flame.rgb565"
cc -std=c11 -Wall -Wextra -Werror -Ivendor/include -c vendor/src/spark.c -o "$tmp/spark.o"
cc -std=c11 -Wall -Wextra -Werror -Ivendor/include -c vendor/src/transfer.c -o "$tmp/transfer.o"
c++ -std=c++11 -Wall -Wextra -Werror -Ivendor/include acceptance.cpp bootloader.cpp host_test.cpp "$tmp/spark.o" "$tmp/transfer.o" -o "$tmp/check"
if "$tmp/check" "$tmp/flame.rgb565" "$tmp/missing.nv" stored; then exit 1; fi
test ! -e "$tmp/missing.nv"
"$tmp/check" "$tmp/flame.rgb565" "$tmp/store.nv" install
cp "$tmp/store.nv" "$tmp/before.nv"
"$tmp/check" "$tmp/flame.rgb565" "$tmp/store.nv" stored
cmp "$tmp/store.nv" "$tmp/before.nv"
