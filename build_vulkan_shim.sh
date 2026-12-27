#!/bin/sh
# build_vulkan_shim.sh
#
# Builds the DXVK-native Vulkan loader shim (libvulkan_shim.so) for Android
# arm64, including the CPU post-processing pipe (shim_postfx.cpp).
#
# Usage: ./build_vulkan_shim.sh
# Output: dxvk-native-1.9.2/build-android/libvulkan_shim.so
#         android_build/lib/arm64-v8a/libvulkan_shim.so

set -eu

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
ROOT="$SCRIPT_DIR"
NDK="${NDK:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}"
TOOLCHAIN="$NDK/toolchains/llvm/prebuilt/linux-arm64"
SYSROOT="$TOOLCHAIN/sysroot"

SHIM_SRC="$ROOT/dxvk-native-1.9.2/src/vulkan"
INC="$ROOT/dxvk-native-1.9.2/include"
OUT_DIR="$ROOT/dxvk-native-1.9.2/build-android"

STAGE="/data/data/com.termux/files/usr/tmp/opencode/vulkan_shim_build"
rm -rf "$STAGE"
mkdir -p "$STAGE"

CXX="$TOOLCHAIN/bin/clang-21"

"$CXX" -std=c++17 -O2 -fPIC -shared -fno-exceptions -fno-rtti \
  --target=aarch64-linux-android34 --sysroot="$SYSROOT" \
  -I"$INC" -I"$INC/vulkan" -I"$SYSROOT/usr/include" \
  -o "$STAGE/libvulkan_shim.so" \
  "$SHIM_SRC/libvulkan_shim.cpp" "$SHIM_SRC/shim_postfx.cpp" \
  2>&1 | head -60

echo "build done: $STAGE/libvulkan_shim.so"

cp -f "$STAGE/libvulkan_shim.so" "$OUT_DIR/libvulkan_shim.so"
cp -f "$STAGE/libvulkan_shim.so" "$ROOT/android_build/lib/arm64-v8a/libvulkan_shim.so"
echo "installed to:"
ls -la "$OUT_DIR/libvulkan_shim.so" "$ROOT/android_build/lib/arm64-v8a/libvulkan_shim.so"