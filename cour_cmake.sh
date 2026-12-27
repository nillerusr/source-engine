#!/bin/sh
# cour_cmake.sh — configure-only CMake Android arm64 build
#
# Mirrors cour.sh/cour_dxvk.sh: configure with the Android NDK + DXVK setup but
# does NOT build.  Run build_cmake.sh afterwards to compile.

set -eu

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
ROOT="$SCRIPT_DIR"

# Prefer an explicit $NDK, then ANDROID_NDK / ANDROID_NDK_HOME (CI), then the
# local Termux NDK install.
if [ -z "${NDK:-}" ]; then
	NDK="${ANDROID_NDK:-${ANDROID_NDK_HOME:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}}"
fi
INSTALL_ROOT="${INSTALL_ROOT:-$ROOT/android_build}"
BUILD_DIR="${BUILD_DIR:-$ROOT/build_cmake}"

echo "==> CMake configure (Makefiles, DXVK, Android arm64)"
cmake -B "$BUILD_DIR" -S "$ROOT" \
  -G "Unix Makefiles" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain-android.cmake" \
  -DCMAKE_ANDROID_NDK="$NDK" \
  -DCMAKE_INSTALL_PREFIX="$INSTALL_ROOT"

echo "==> Configured. Run ./build_cmake.sh to compile."
