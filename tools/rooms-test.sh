#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. rakt/squad.sh
clang++ -std=c++17 -O2 -I"$sodium_dir/include" tools/rooms-test.cpp "$sodium_dir/lib/libsodium.a" -o build/rooms-test
build/rooms-test
