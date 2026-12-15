#!/bin/bash
set -euo pipefail

: "${IOS_DEPLOYMENT_TARGET:=18.0}"

SDL_FRAMEWORK="build/ios/SDLDerived/Build/Products/Release-iphoneos/SDL2.framework"
OUTPUT_DIR="build/ios/inputsystem-objects"
LIBRARY="build/ios/libinputsystem-ios-arm64.a"

if [[ ! -d "$SDL_FRAMEWORK" ]]; then
	echo "SDL2 iOS framework not found at $SDL_FRAMEWORK" >&2
	exit 1
fi

mkdir -p "$OUTPUT_DIR"

sources=(
	"inputsystem/inputsystem.cpp"
	"inputsystem/joystick_sdl.cpp"
	"inputsystem/touch_sdl.cpp"
	"inputsystem/key_translation.cpp"
	"inputsystem/steamcontroller.cpp"
	"public/tier0/memoverride.cpp"
)
objects=()

for source in "${sources[@]}"; do
	object="$OUTPUT_DIR/$(basename "$source" .cpp).o"
	xcrun --sdk iphoneos clang++ \
		-target "arm64-apple-ios${IOS_DEPLOYMENT_TARGET}" \
		-arch arm64 \
		-isysroot "$(xcrun --sdk iphoneos --show-sdk-path)" \
		-std=c++11 \
		-fPIC \
		-fsigned-char \
		-fpermissive \
		-DOSX=1 \
		-D_OSX=1 \
		-DPOSIX=1 \
		-D_POSIX=1 \
		-DPLATFORM_POSIX=1 \
		-DGNUC=1 \
		-DNO_HOOK_MALLOC=1 \
		-DNO_MEMOVERRIDE_NEW_DELETE=1 \
		-DPLATFORM_64BITS=1 \
		-DVERSION_SAFE_STEAM_API_INTERFACES=1 \
		-Iinputsystem \
		-Icommon \
		-Ipublic \
		-Ipublic/tier0 \
		-Ipublic/tier1 \
		-I"$SDL_FRAMEWORK/Headers" \
		-c "$source" \
		-o "$object"
	objects+=("$object")
done

libtool -static -o "$LIBRARY" "${objects[@]}"
lipo -archs "$LIBRARY"
