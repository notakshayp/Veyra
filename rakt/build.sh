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
sed -i '' 's/macos: Link { c_sources: \["messages.c"\] }//' "$stage/veyra/package.blood"
(cd "$stage" && blood build veyra --release --opt 3 --emit staticlib --emit-header ../veyra.h -o ../veyra.a)
for c in rakt/kit/platform/messages.c veyra/messages.c; do
 o="$stage/$(echo "$c" | tr / _).o"; clang -c -O2 -arch arm64 -mmacosx-version-min=15.0 "$c" -o "$o"; ar -rs build/veyra.a "$o" 2>/dev/null
done
# Only those two, and the crash handler Blood puts into every program, may call it by its own name.
[ "$(nm -u build/veyra.a 2>/dev/null | grep -c '_objc_msgSend$')" = 3 ] || { echo "the engine calls objc_msgSend directly again: see veyra/messages.c" >&2; exit 1; }
