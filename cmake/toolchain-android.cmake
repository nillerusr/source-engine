# Android ARM64 NDK toolchain for the Source Engine CMake build.
set(CMAKE_SYSTEM_NAME Android)
set(CMAKE_SYSTEM_VERSION 34)
set(CMAKE_ANDROID_ARCH_ABI arm64-v8a)

# Locate the NDK. Prefer an explicit -DANDROID_NDK / $ENV{ANDROID_NDK} /
# $ENV{ANDROID_NDK_HOME} so the same toolchain works in CI (Linux x64) and on
# Termux (Linux arm64). Fall back to the local Termux NDK install.
if(NOT CMAKE_ANDROID_NDK)
	if(DEFINED ENV{ANDROID_NDK} AND NOT "$ENV{ANDROID_NDK}" STREQUAL "")
		set(CMAKE_ANDROID_NDK "$ENV{ANDROID_NDK}")
	elseif(DEFINED ENV{ANDROID_NDK_HOME} AND NOT "$ENV{ANDROID_NDK_HOME}" STREQUAL "")
		set(CMAKE_ANDROID_NDK "$ENV{ANDROID_NDK_HOME}")
	else()
		set(CMAKE_ANDROID_NDK "/data/user/0/com.termux/files/home/android-sdk/ndk/29.0.14206865")
	endif()
endif()

set(CMAKE_ANDROID_STL_TYPE c++_shared)

# Point CMake at the NDK toolchain
set(CMAKE_ANDROID_NDK_TOOLCHAIN_VERSION clang)

# Detect the host tag of the NDK prebuilt toolchain (linux-x86_64 on CI,
# linux-arm64 on Termux) instead of hardcoding one.
if(EXISTS "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64")
	set(_SE_NDK_HOST_TAG "linux-x86_64")
else()
	set(_SE_NDK_HOST_TAG "linux-arm64")
endif()
set(_SE_NDK_BIN "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/${_SE_NDK_HOST_TAG}/bin")

# Using the clang binaries directly avoids wrapper-script shebang issues in some
# environments.
set(CMAKE_C_COMPILER "${_SE_NDK_BIN}/clang")
set(CMAKE_CXX_COMPILER "${_SE_NDK_BIN}/clang++")
set(CMAKE_AR "${_SE_NDK_BIN}/llvm-ar")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
