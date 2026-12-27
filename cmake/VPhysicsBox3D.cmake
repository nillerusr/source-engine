# =============================================================================
# VPhysics-Box3D — build the standalone Box3D-backed vphysics backend and install
# it next to the other engine .so files (lib/arm64-v8a/libvphysics.so).
#
# VPhysics-Box3D is its own CMake project (its own C++20/C17 settings and its
# own tier0/tier1 targets), so it is configured and built out-of-tree through
# ExternalProject to avoid target-name and global-property clashes with the
# main build. It reuses the same Android toolchain file and the main tree as
# its Source SDK headers (SOURCE_SDK_DIR).
# =============================================================================

if(NOT SE_BUILD_VPHYSICS_BOX3D)
  return()
endif()

set(_SE_BOX3D_SRC "${SE_SRC_ROOT}/VPhysics-Box3D")
if(NOT EXISTS "${_SE_BOX3D_SRC}/CMakeLists.txt")
  message(STATUS "VPhysics-Box3D: source tree not found at ${_SE_BOX3D_SRC}, skipping")
  return()
endif()

include(ExternalProject)

set(_SE_BOX3D_BIN "${CMAKE_BINARY_DIR}/vphysics_box3d")
set(_SE_BOX3D_INSTALL "${CMAKE_INSTALL_PREFIX}/${SE_LIBDIR}")

ExternalProject_Add(vphysics_box3d
  SOURCE_DIR "${_SE_BOX3D_SRC}"
  BINARY_DIR "${_SE_BOX3D_BIN}"
  CMAKE_GENERATOR "${CMAKE_GENERATOR}"
  CMAKE_ARGS
    "-DCMAKE_TOOLCHAIN_FILE=${SE_SRC_ROOT}/cmake/toolchain-android.cmake"
    "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
    "-DCMAKE_ANDROID_NDK=${CMAKE_ANDROID_NDK}"
    "-DSOURCE_SDK_DIR=${SE_SRC_ROOT}"
    "-DBOX3D_SAMPLES=OFF"
    "-DBOX3D_UNIT_TESTS=OFF"
    "-DBOX3D_BENCHMARKS=OFF"
    "-DBOX3D_DOCS=OFF"
    "-DBOX3D_VALIDATE=OFF"
  BUILD_BYPRODUCTS "${_SE_BOX3D_BIN}/src/vphysics.so"
  INSTALL_COMMAND
    "${CMAKE_COMMAND}" -E make_directory "${_SE_BOX3D_INSTALL}"
  COMMAND
    "${CMAKE_COMMAND}" -E copy_if_different
      "${_SE_BOX3D_BIN}/src/vphysics.so"
      "${_SE_BOX3D_INSTALL}/libvphysics.so"
)

# Match the other modules: the release package ships stripped .so files.
if(NOT MSVC)
  ExternalProject_Add_Step(vphysics_box3d strip
    COMMAND "${CMAKE_STRIP}" --strip-unneeded "${_SE_BOX3D_INSTALL}/libvphysics.so"
    DEPENDEES install
    COMMENT "Stripping libvphysics.so"
  )
endif()
