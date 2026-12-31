#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
. rakt/squad.sh
clang++ -std=c++17 -O2 -I"$sodium_dir/include" tools/direct-test.cpp "$sodium_dir/lib/libsodium.a" -o build/direct-test
build/direct-test
clang++ -std=c++17 -O2 -I"$sodium_dir/include" tools/forward-test.cpp "$sodium_dir/lib/libsodium.a" -o build/forward-test
build/forward-test
