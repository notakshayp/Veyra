#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
. rakt/squad.sh
s=$sodium_dir
o=$opus_dir
clang++ -std=c++17 -O2 -I"$s/include" -I"$o/include/opus" tools/link-test.cpp "$s/lib/libsodium.a" "$o/lib/libopus.a" -o build/link-test
build/link-test
