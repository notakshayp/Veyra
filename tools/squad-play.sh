#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
[ "${1:-}" = --built ] || sh tools/squad-build.sh
d=$(mktemp -d "$PWD/build/crew.XXXXXX")
trap 'rm -f "$d/code"' EXIT
echo "$d"
export SIMULATE=1 SQUAD_TEST="$d/code"
SQUAD_HOST=1 build/squad-check build/look --selftest --seed 90210 --size 480x300 >"$d/host.log" 2>&1 &
host=$!
guest=0
build/squad-check build/look --selftest --seed 90210 --size 480x300 >"$d/guest.log" 2>&1 || guest=$?
h=0; wait "$host" || h=$?
cat "$d/host.log" "$d/guest.log"
test "$guest" = 0 && test "$h" = 0
