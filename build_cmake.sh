#!/bin/sh
# build_cmake.sh — build-only Android arm64 CMake build
#
# Requires an already-configured build tree (run ./cour_cmake.sh first).
# Compiles, installs into android_build/lib/arm64-v8a like build_android.sh,
# strips the .so and adds libc++_shared.so.
#
# Uses Make (not Ninja) because Ninja is too memory hungry on this device.

set -eu

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
ROOT="$SCRIPT_DIR"

if [ -z "${NDK:-}" ]; then
	NDK="${ANDROID_NDK:-${ANDROID_NDK_HOME:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}}"
fi
if [ -d "$NDK/toolchains/llvm/prebuilt/linux-x86_64" ]; then
	NDK_HOST_TAG="linux-x86_64"
else
	NDK_HOST_TAG="linux-arm64"
fi
TOOLCHAIN="$NDK/toolchains/llvm/prebuilt/$NDK_HOST_TAG"
INSTALL_ROOT="${INSTALL_ROOT:-$ROOT/android_build}"
LIB_DIR="$INSTALL_ROOT/lib/arm64-v8a"
BUILD_DIR="${BUILD_DIR:-$ROOT/build_cmake}"
JOBS="${JOBS:-$(nproc)}"
TARGETS="${TARGETS:-}"

if [ ! -f "$BUILD_DIR/Makefile" ]; then
	echo "Build tree not configured. Run ./cour_cmake.sh first." >&2
	exit 1
fi

# Keep the prebuilt lib dir that the waf build produced (SDL3, dxvk etc.) so a
# partial CMake build still layers its .so on top of the existing ones.
mkdir -p "$LIB_DIR"

echo "==> CMake build ($BUILD_DIR)"
if [ -n "$TARGETS" ]; then
	cmake --build "$BUILD_DIR" --target $TARGETS -- -j"$JOBS"
else
	cmake --build "$BUILD_DIR" -- -j"$JOBS"
fi

echo "==> CMake install"
cmake --install "$BUILD_DIR"

echo "==> copy libc++_shared.so"
LIBCXX_SHARED="${LIBCXX_SHARED:-$(find "$NDK/toolchains/llvm/prebuilt" -type f -path '*/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so' -print -quit)}"
if [ ! -f "$LIBCXX_SHARED" ]; then
	echo "Unable to find ARM64 libc++_shared.so under $NDK" >&2
	exit 1
fi
mkdir -p "$LIB_DIR"
cp "$LIBCXX_SHARED" "$LIB_DIR/libc++_shared.so"

echo "==> strip .so"
STRIP="${STRIP:-$TOOLCHAIN/bin/llvm-strip}"
find "$INSTALL_ROOT" -type f -name '*.so' -exec "$STRIP" --strip-unneeded {} +

echo "==> done. libs in $LIB_DIR"
ls -la "$LIB_DIR" | head -40