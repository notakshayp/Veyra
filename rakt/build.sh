#!/bin/sh
# Check the Blood side and build it as a library with a C header.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
PATH="$PWD/build/blood:$PATH"; export PATH
case "$(blood --version)" in "blood 0.0.19 "*) ;; *) echo 'Blood 0.0.19 is needed in PATH or build/blood' >&2; exit 1;; esac
blood check
blood test
# Blood 0.0.19 refuses link flags on a static library; clang links instead.
stage=$(mktemp -d "$PWD/build/archive.XXXXXX"); trap 'rm -rf "$stage"' EXIT
mkdir "$stage/rakt"; cp -R workspace.blood veyra "$stage/"; cp -R rakt/kit "$stage/rakt/"
sed -i '' '/macos: Link/d' "$stage/rakt/kit/package.blood"
(cd "$stage" && blood build veyra --release --opt 3 --emit staticlib --emit-header ../veyra.h -o ../veyra.a)
