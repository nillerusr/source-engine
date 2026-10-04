#!/bin/sh

set -eu
NDK="${NDK:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}"
TOOLCHAIN="${TOOLCHAIN:-$NDK/toolchains/llvm/prebuilt/linux-arm64}"
export PATH="$TOOLCHAIN/bin:$PATH"
export CC="$TOOLCHAIN/bin/aarch64-linux-android34-clang"
export CXX="$TOOLCHAIN/bin/aarch64-linux-android34-clang++"
export STRIP="$TOOLCHAIN/bin/llvm-strip"
python ./waf build
python ./waf install

INSTALL_ROOT="${INSTALL_ROOT:-android_build}"
STRIP="${STRIP:-llvm-strip}"
LIB_DIR="${LIB_DIR:-$INSTALL_ROOT/lib/arm64-v8a}"
LIBCXX_SHARED="${LIBCXX_SHARED:-$(find "$NDK/toolchains/llvm/prebuilt" -type f -path '*/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so' -print -quit)}"

if [ ! -f "$LIBCXX_SHARED" ]; then
	echo "Unable to find ARM64 libc++_shared.so under $NDK" >&2
	exit 1
fi

mkdir -p "$LIB_DIR"
cp "$LIBCXX_SHARED" "$LIB_DIR/libc++_shared.so"

find "$INSTALL_ROOT" -type f -name '*.so' -exec "$STRIP" --strip-unneeded {} +
