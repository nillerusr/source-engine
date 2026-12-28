# =============================================================================
# Source Engine — CMake build (Android / DXVK native target)
#
# Replaces the waf build for the 'game' project on Android.
#
#   cmake -B build-cmake -DCMAKE_TOOLCHAIN_FILE=.../cmake/toolchain-android.cmake
#   cmake --build build-cmake -j$(nproc)
# =============================================================================

cmake_minimum_required(VERSION 3.21)

set(SE_VERSION "SourceEngine CMake")

project(source-engine C CXX)

# --- Options ---------------------------------------------------------------
option(SE_ENABLE_DXVK "Build with DXVK native (D3D9->Vulkan), no togl" ON)
option(SE_ENABLE_COMMON_COMPILE_OPTIONS "Apply shared compile flags" ON)
option(SE_BUILD_GAMEUI "Build GameUI" ON)
option(SE_BUILD_SERVERBROWSER "Build server browser" ON)
option(SE_BUILD_VPHYSICS_BOX3D "Build the VPhysics-Box3D backend (libvphysics.so)" ON)

# --- Root dir --------------------------------------------------------------
get_filename_component(SE_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
set(SE_DXVK_ROOT "${SE_SRC_ROOT}/dxvk-native-1.9.2")

# --- Common include paths / defines (mirrors wscript define_platform) ------
set(SE_COMMON_INCLUDES
  "${SE_SRC_ROOT}/common"
)

set(SE_PLATFORM_DEFINES
  ANDROID=1
  _ANDROID=1
  LINUX=1
  _LINUX=1
  POSIX=1
  _POSIX=1
  GNUC
  NO_HOOK_MALLOC
  _DLL_EXT=.so
  NDEBUG
  PLATFORM_64BITS
  USE_SDL
  SDL_ENABLE_OLD_NAMES
  VERSION_SAFE_STEAM_API_INTERFACES
  DX_TO_GL_ABSTRACTION
  GL_GLEXT_PROTOTYPES
  BINK_VIDEO
)
if(SE_ENABLE_DXVK)
  list(APPEND SE_PLATFORM_DEFINES
    DXVK_NATIVE
    DXVK_USE_ENGINE_WINDOWS_TYPES
  )
endif()

# --- Android NDK paths -----------------------------------------------------
if(ANDROID)
  # lib/android/aarch64 comes from the source-engine-libs submodule and may not
  # contain the SDL3/DXVK prebuilts; prebuilt/android/aarch64 (tracked in this
  # repo) fills the gap so a clean checkout links cleanly.
  set(SE_NDK_LIBDIRS
    "${SE_SRC_ROOT}/lib/android/aarch64"
    "${SE_SRC_ROOT}/prebuilt/android/aarch64"
  )
  set(SE_NDK_LIBDIR "${SE_SRC_ROOT}/lib/android/aarch64")
  set(SE_LIBDIR "lib/arm64-v8a")
  set(SE_EXTRA_LINK_LIBS
    dxvk_d3d9
    android_support
    SDL3
    freetype2
    jpeg
    png
    curl
    z
    opus
    log
  )
  # DXVK native include roots
  set(SE_COMMON_INCLUDES ${SE_COMMON_INCLUDES}
    "${SE_DXVK_ROOT}/include"
    "${SE_DXVK_ROOT}/include/native"
    "${SE_DXVK_ROOT}/include/native/windows"
    "${SE_DXVK_ROOT}/include/native/directx"
  )
  # SDL headers (waf added these under android globals)
  set(SE_COMMON_INCLUDES ${SE_COMMON_INCLUDES}
    "${SE_SRC_ROOT}/SDL/include"
    "${SE_SRC_ROOT}/SDL/include/SDL3"
    "${SE_SRC_ROOT}/thirdparty/freetype/include"
    "${SE_SRC_ROOT}/thirdparty/fontconfig"
    "${SE_SRC_ROOT}/thirdparty/openal-soft/include"
    "${SE_SRC_ROOT}/thirdparty/curl/include"
  )
endif()

set(SE_COMMON_COMPILE_FLAGS
  -fno-strict-aliasing
  -funwind-tables
  -g
  -fsigned-char
  -fvisibility=hidden
  -DANDROID
  -D__ANDROID__
  -ffast-math
  -funsafe-math-optimizations
  -ftree-vectorize
  -fpermissive
  -pipe
  -w
)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Install root mirrors waf's build_android.sh (android_build/).
if(NOT ANDROID)
  message(FATAL_ERROR "This CMake build targets Android only (pass the Android toolchain file).")
endif()
if(NOT CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "${SE_SRC_ROOT}/android_build")
endif()

add_compile_options(${SE_COMMON_COMPILE_FLAGS})

# Platform global definitions (mirrors wscript define_platform)
add_compile_definitions(${SE_PLATFORM_DEFINES})

include(./cmake/modules.cmake)

if(ANDROID)
  link_directories(${SE_NDK_LIBDIRS})
endif()

# add_subdirectory, ordered by dependency (dependencies first so CMake targets
# exist before they are referenced by se_module()).
add_subdirectory(tier0)
add_subdirectory(mathlib)
add_subdirectory(tier1)
add_subdirectory(tier2)
add_subdirectory(tier3)
add_subdirectory(vstdlib)
add_subdirectory(vpklib)
add_subdirectory(vtf)
add_subdirectory(bitmap)
add_subdirectory(datamodel)
add_subdirectory(dmxloader)
add_subdirectory(choreoobjects)
add_subdirectory(particles)
add_subdirectory(scenefilecache)
add_subdirectory(soundemittersystem)
add_subdirectory(studiorender)
add_subdirectory(materialsystem/shaderlib)
add_subdirectory(vgui2/vgui_controls)
add_subdirectory(vgui2/vgui_surfacelib)
add_subdirectory(vgui2/matsys_controls)
add_subdirectory(filesystem)
add_subdirectory(datacache)
add_subdirectory(stub_steam)
add_subdirectory(scripting/lua)
add_subdirectory(appframework)
add_subdirectory(materialsystem)
add_subdirectory(materialsystem/shaderapidx9)
add_subdirectory(materialsystem/stdshaders)
add_subdirectory(engine)
add_subdirectory(engine/voice_codecs/minimp3)
add_subdirectory(engine/voice_codecs/opus)
add_subdirectory(inputsystem)
add_subdirectory(vgui2/src)
add_subdirectory(vguimatsurface)
add_subdirectory(video)
add_subdirectory(serverbrowser)
add_subdirectory(gameui)
add_subdirectory(game/client)
add_subdirectory(game/server)
add_subdirectory(launcher)

include(cmake/VPhysicsBox3D.cmake)