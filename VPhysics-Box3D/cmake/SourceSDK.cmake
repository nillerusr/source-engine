if( NOT EXISTS "${SOURCE_SDK_DIR}/src/public/vphysics_interface.h" )
	if( NOT EXISTS "${SOURCE_SDK_DIR}/public/vphysics_interface.h" )
		message( FATAL_ERROR "SOURCE_SDK_DIR does not point at a Source SDK 2013 checkout or the main source-engine tree: ${SOURCE_SDK_DIR}" )
	endif()
endif()

add_library( source_sdk INTERFACE )

if( EXISTS "${SOURCE_SDK_DIR}/src/public/vphysics_interface.h" )
	set( SOURCE_SDK_SRC "${SOURCE_SDK_DIR}/src" )
else()
	# Main source-engine tree layout: <root>/public, <root>/common, <root>/tier1 ...
	set( SOURCE_SDK_SRC "${SOURCE_SDK_DIR}" )
endif()

target_include_directories( source_sdk SYSTEM INTERFACE
	"${SOURCE_SDK_SRC}"
	"${SOURCE_SDK_SRC}/public"
	"${SOURCE_SDK_SRC}/public/tier0"
	"${SOURCE_SDK_SRC}/public/tier1"
	"${SOURCE_SDK_SRC}/common"
	"${SOURCE_SDK_SRC}/mathlib"
)

target_compile_definitions( source_sdk INTERFACE
	$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>:PLATFORM_64BITS>
	DLLNAME=vphysics
	$<$<CONFIG:Debug>:DEBUG;_DEBUG>
	$<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

if( WIN32 )
	target_compile_definitions( source_sdk INTERFACE
		WIN32 _WIN32 _WINDOWS _USRDLL
		$<IF:$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>,WIN64;_WIN64;COMPILER_MSVC64,COMPILER_MSVC32>
		COMPILER_MSVC
		_DLL_EXT=.dll
		_CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
	)
	target_compile_options( source_sdk INTERFACE
		/Zc:__cplusplus
		/Zc:threadSafeInit-
		/Zc:inline
		/GF
		/Gw
		/fp:precise
	)
elseif( CMAKE_SYSTEM_NAME STREQUAL "Linux" OR ANDROID )
	target_compile_definitions( source_sdk INTERFACE
		GNUC POSIX _POSIX LINUX _LINUX
		COMPILER_GCC
		_DLL_EXT=.so
	)
	if( ANDROID )
		target_compile_definitions( source_sdk INTERFACE
			ANDROID=1 _ANDROID=1 __ANDROID__
			NO_HOOK_MALLOC
		)
	endif()
else()
	message( FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}" )
endif()
