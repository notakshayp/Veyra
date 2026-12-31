#!/bin/sh
# Exercise the IPv4-only socket, approval and co-op transport on a single Mac.
# Compile a private copy with a loopback stand-in for interface discovery.
# The game and its production headers are never modified.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
. rakt/squad.sh
testdir=$(mktemp -d "$PWD/build/tailnet-test.XXXXXX")
trap 'rm -rf "$testdir"' EXIT
cp src/squad/link.h src/squad/stun.h src/squad/send-clock.h "$testdir"
cat > "$testdir/tailnet.h" <<'EOF'
#pragma once
#include <arpa/inet.h>
#include <net/if.h>
#include <ifaddrs.h>
namespace squad {
inline bool tailIPv4(uint32_t host){return host==INADDR_LOOPBACK;}
struct TailInterface {
 in_addr ip{};unsigned index=0;
 bool valid()const{return index&&tailIPv4(ntohl(ip.s_addr));}
 static TailInterface current(){return {{htonl(INADDR_LOOPBACK)},if_nametoindex("lo0")};}
};
}
EOF
clang++ -std=c++17 -O2 -I"$testdir" -I"$sodium_dir/include" tools/tailnet-test.cpp "$sodium_dir/lib/libsodium.a" -o "$testdir/check"
"$testdir/check"
