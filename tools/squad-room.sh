#!/bin/sh
# Needs the room service: cd rooms && npx wrangler dev
set -eu
cd "$(dirname "$0")/.."
[ "${1:-}" = --built ] || sh tools/squad-build.sh
d=$(mktemp -d "$PWD/build/room.XXXXXX")
export SIMULATE=1 SQUAD_ROOM=1 SQUAD_TEST="$d/code" VEYRA_ROOMS="${VEYRA_ROOMS:-http://127.0.0.1:8787}"
SQUAD_HOST=1 build/squad-check build/look --selftest --size 480x300 >"$d/host.log" 2>&1 </dev/null &
host=$!; g=0; h=0
build/squad-check build/look --selftest --size 480x300 >"$d/guest.log" 2>&1 </dev/null || g=$?
wait "$host" || h=$?
sed 's/^/host  /' "$d/host.log"; sed 's/^/guest /' "$d/guest.log"
test "$g" = 0 && test "$h" = 0
