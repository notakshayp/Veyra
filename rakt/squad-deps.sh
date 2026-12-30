#!/bin/sh
# Rebuild both static archives at the same deployment target as the game.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/squad-deps
cd build/squad-deps
export MACOSX_DEPLOYMENT_TARGET=15.0
root=$PWD
build_library(){
 url=$1; sha=$2; folder=$3; archive=$folder.tar.gz
 [ -s "$archive" ] || curl -fSL --retry 2 --max-time 95 "$url" -o "$archive"
 echo "$sha  $archive" | shasum -a 256 -c -
 tar -xzf "$archive"
 (cd "$folder"; ./configure --prefix="$root/prefix" --disable-shared --enable-static; make -j3; make install)
}
build_library https://download.libsodium.org/libsodium/releases/libsodium-1.0.22.tar.gz adbdd8f16149e81ac6078a03aca6fc03b592b89ef7b5ed83841c086191be3349 libsodium-1.0.22
cp libsodium-1.0.22/LICENSE prefix/LICENSE
build_library https://ftp.osuosl.org/pub/xiph/releases/opus/opus-1.6.1.tar.gz 6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1 opus-1.6.1
cp opus-1.6.1/COPYING prefix/COPYING
