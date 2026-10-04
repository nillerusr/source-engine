#!/bin/sh
# Build + install the Android arm64 engine using DXVK native (no togl / no OpenGL ES).

set -eu

NDK="${NDK:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}"
TOOLCHAIN="${TOOLCHAIN:-$NDK/toolchains/llvm/prebuilt/linux-arm64}"
export PATH="$TOOLCHAIN/bin:$PATH"
export CC="$TOOLCHAIN/bin/aarch64-linux-android34-clang"
export CXX="$TOOLCHAIN/bin/aarch64-linux-android34-clang++"
export STRIP="$TOOLCHAIN/bin/llvm-strip"

export CFLAGS="${CFLAGS:--O2 -g0 -fno-lto -fomit-frame-pointer}"
export CXXFLAGS="${CXXFLAGS:--DNO_STD_REGEX=1 -Wno-error -O2 -g0 -fno-lto -fomit-frame-pointer}"
export LDFLAGS=""

# Configure (idempotent) with the DXVK backend, then build and install.
python3 ./waf configure --out=build_dxvk -T release \
  --prefix=android_build \
  --android=aarch64,host,34 \
  --target=android_build/aarch64 \
  --disable-warns \
  --dxvk \
  --build-games=hl2 \
  --enable-opus

python3 ./waf build --out=build_dxvk
python3 ./waf install --out=build_dxvk

INSTALL_ROOT="${INSTALL_ROOT:-android_build}"
LIB_DIR="${LIB_DIR:-$INSTALL_ROOT/lib/arm64-v8a}"
LIBCXX_SHARED="${LIBCXX_SHARED:-$(find "$NDK/toolchains/llvm/prebuilt" -type f -path '*/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so' -print -quit)}"

mkdir -p "$LIB_DIR"

# DXVK native D3D9 implementation (built separately with meson).
DXVK_D3D9="${DXVK_D3D9:-dxvk-native-1.9.2/build-android/src/d3d9/libdxvk_d3d9.so}"
if [ ! -f "$DXVK_D3D9" ]; then
	echo "Missing $DXVK_D3D9; build dxvk-3.1.1 first (see dxvk-3.1.1/toolchain-android-aarch64.cross)." >&2
	exit 1
fi
cp "$DXVK_D3D9" "$LIB_DIR/libdxvk_d3d9.so"

if [ ! -f "$LIBCXX_SHARED" ]; then
	echo "Unable to find ARM64 libc++_shared.so under $NDK" >&2
	exit 1
fi
cp "$LIBCXX_SHARED" "$LIB_DIR/libc++_shared.so"

# Drop any stale togl library left over from a previous (non-DXVK) install.
rm -f "$LIB_DIR/libtogl.so"

find "$INSTALL_ROOT" -type f -name '*.so' -exec "$STRIP" --strip-unneeded {} +
