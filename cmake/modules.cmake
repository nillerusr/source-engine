# =============================================================================
# se_module() — module builder mirroring waf's bld.shlib()/bld.stlib().
#
#   se_module(KIND NAME SOURCES INCLUDES DEFINES LIBS)
#
# KIND: 'stlib' (static) or 'shlib' (shared).  NAME becomes the CMake target.
# For 'shlib' on Android the output is installed into the lib dir with the
# conventional lib<name>.so name.
# =============================================================================

function(se_module KIND NAME SOURCES INCLUDES DEFINES LIBS)
  set(_target ${NAME})

  if(${KIND} STREQUAL "stlib")
    add_library(${_target} STATIC ${SOURCES})
    set_target_properties(${_target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
  elseif(${KIND} STREQUAL "shlib")
    add_library(${_target} SHARED ${SOURCES})
    set_target_properties(${_target} PROPERTIES
      PREFIX "lib"
      OUTPUT_NAME "${_target}")
  endif()

  target_include_directories(${_target} PRIVATE
    ${SE_COMMON_INCLUDES}
    ${INCLUDES})

  if(DEFINED DEFINES)
    target_compile_definitions(${_target} PRIVATE ${DEFINES})
  endif()

  # Resolve dependency names: engine modules become CMake targets, system libs
  # are passed straight through to the linker.  Uppercase waf store names are
  # mapped to real libraries (LIB_DL='dl', LIB_M='m', LIB_LOG='log', ...).
set(_map
    DL;dl
    M;m
    LOG;log
    RT;rt
    BZ2;bz2
    Z;z
    ZLIB;z
    JPEG;jpeg
    PNG;png
    CURL;curl
    FT2;freetype2
    FC;fontconfig
    SDL3;SDL3
    OPENAL;openal
    ICONV;iconv
    UNWIND;unwind
    ANDROID_SUPPORT;android_support
    EXPAT;expat
    CRYPTO;crypto
    SSL;ssl
    OPUS;opus
    USER32;user32
    SHELL32;shell32
    ADVAPI32;advapi32
    WS2_32;ws2_32
  )
  # System libs available in the NDK sysroot. bionic has no librt; libz is
  # part of the NDK sysroot. Prebuilt .a like android_support come from the
  # lib submodule and are probed below.
  set(_sys_always dl m log z)
  set(_deps "")
  foreach(_lib IN LISTS LIBS)
    if(TARGET ${_lib})
      list(APPEND _deps ${_lib})
    else()
      set(_real_name ${_lib})
      list(FIND _map ${_lib} _idx)
      if(NOT _idx EQUAL -1)
        math(EXPR _valIdx "${_idx} + 1")
        list(GET _map ${_valIdx} _real_name)
      endif()
      # Only link system libs that are actually available for this target:
      # waf does the same (a missing pkg-config / .a simply gets skipped).
      if(_real_name IN_LIST _sys_always)
        list(APPEND _deps ${_real_name})
      elseif(TARGET se_prebuilt::${_real_name})
        list(APPEND _deps se_prebuilt::${_real_name})
      else()
        # Probe the prebuilt lib dirs for lib<name>.{so,a}
        set(_found_prebuilt FALSE)
        foreach(_libdir IN LISTS SE_NDK_LIBDIRS SE_NDK_LIBDIR)
          if(_found_prebuilt)
            break()
          endif()
          foreach(_ext so a)
            if(EXISTS "${_libdir}/lib${_real_name}.${_ext}")
              set(_found_prebuilt TRUE)
              break()
            endif()
          endforeach()
        endforeach()
        if(_found_prebuilt)
          list(APPEND _deps ${_real_name})
        else()
          message(STATUS "se_module: skipping unavailable lib '${_lib}' (${_real_name}) for ${NAME}")
        endif()
      endif()
    endif()
  endforeach()
  if(_deps)
    target_link_libraries(${_target} PRIVATE ${_deps})
  endif()

  if(SE_EXTRA_LINK_LIBS)
    target_link_libraries(${_target} PRIVATE ${SE_EXTRA_LINK_LIBS})
  endif()

  if(${KIND} STREQUAL "shlib")
    set_target_properties(${_target} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    install(TARGETS ${_target}
      LIBRARY DESTINATION "${SE_LIBDIR}"
      RUNTIME DESTINATION "${SE_LIBDIR}")
  else()
    set_target_properties(${_target} PROPERTIES
      ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
  endif()

  if(SE_ENABLE_COMMON_COMPILE_OPTIONS)
    target_compile_options(${_target} PRIVATE ${SE_COMMON_COMPILE_FLAGS})
  endif()
endfunction()