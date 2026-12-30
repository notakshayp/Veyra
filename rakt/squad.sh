# Source in the app and simulator builds. Both use the exact same static libraries.
if [ -f "$PWD/build/squad-deps/prefix/COPYING" ]; then
 SODIUM_DIR="$PWD/build/squad-deps/prefix"
 OPUS_DIR=$SODIUM_DIR
fi
sodium_dir=${SODIUM_DIR:-$(brew --prefix libsodium)}
opus_dir=${OPUS_DIR:-$(brew --prefix opus)}
if [ ! -e "$sodium_dir/lib/libsodium.a" ] || [ ! -e "$opus_dir/lib/libopus.a" ]; then
 echo "Install libsodium and opus (brew install libsodium opus) to build co-op." >&2
 exit 1
fi
