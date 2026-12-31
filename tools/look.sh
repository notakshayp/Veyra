#!/bin/sh
# Render proof scenes and stack small copies for review. usage: tools/look.sh OUT scene,scene
set -eu
cd "$(dirname "$0")/.."
mkdir -p "$1"
PROOF=$2 build/shot-rakt "$1" --size ${SIZE:-1600x900} 2>&1 | grep -E "seconds|complete|error|rror:"
