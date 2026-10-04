#!/bin/sh
# Configure the Android arm64 build to use DXVK native (D3D9 -> Vulkan) instead of togl/togles.

NDK="${NDK:-/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865}"
TOOLCHAIN="${TOOLCHAIN:-$NDK/toolchains/llvm/prebuilt/linux-arm64}"
export PATH="$TOOLCHAIN/bin:$PATH"
export CC="$TOOLCHAIN/bin/aarch64-linux-android34-clang"
export CXX="$TOOLCHAIN/bin/aarch64-linux-android34-clang++"
export STRIP="$TOOLCHAIN/bin/llvm-strip"

export CFLAGS="-O2 -g0 -fno-lto -fomit-frame-pointer"
export CXXFLAGS="-DNO_STD_REGEX=1 -Wno-error -O2 -g0 -fno-lto -fomit-frame-pointer"
export LDFLAGS=""

python3 ./waf configure --out=build_dxvk -T release \
  --prefix=android_build \
  --android=aarch64,host,34 \
  --target=android_build/aarch64 \
  --disable-warns \
  --dxvk \
  --build-games=hl2 \
  --enable-opus
