#!/bin/sh
# Make one trial version of the shaders: tools/variant.sh NAME FILE.py ; FILE.py
# edits shaders/ in place, and everything is put back afterwards.
set -e
cd "$(dirname "$0")/.."
rm -rf build/exp/keep; mkdir -p build/exp/keep; cp -p shaders/* build/exp/keep/
cp -p build/veyra.metal build/exp/main.metal
trap 'cp -p build/exp/keep/* shaders/; python3 bake.py >/dev/null; python3 rakt/metalize.py >/dev/null' EXIT
python3 "$2"; python3 bake.py >/dev/null; python3 rakt/metalize.py >/dev/null; cp build/veyra.metal "build/exp/$1.metal"
