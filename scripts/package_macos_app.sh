#!/bin/sh
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
APP_NAME="Retro Tank Battle"
APP_DIR="$ROOT_DIR/dist/$APP_NAME.app"
APP_CONTENTS="$APP_DIR/Contents"
APP_MACOS="$APP_CONTENTS/MacOS"
APP_FRAMEWORKS="$APP_CONTENTS/Frameworks"
APP_RESOURCES="$APP_CONTENTS/Resources"
APP_EXECUTABLE="$APP_MACOS/tank_battle"
SDL_SOURCE="/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib"
SDL_TARGET="$APP_FRAMEWORKS/libSDL2-2.0.0.dylib"
ZIP_PATH="$ROOT_DIR/dist/$APP_NAME-mac-arm64.zip"

cd "$ROOT_DIR"
make

rm -rf "$APP_DIR"
mkdir -p "$APP_MACOS" "$APP_FRAMEWORKS" "$APP_RESOURCES"

cp "$ROOT_DIR/build/tank_battle" "$APP_EXECUTABLE"
cp "$SDL_SOURCE" "$SDL_TARGET"
cp "$ROOT_DIR/packaging/Info.plist" "$APP_CONTENTS/Info.plist"

chmod u+w "$APP_EXECUTABLE" "$SDL_TARGET"

install_name_tool -id "@executable_path/../Frameworks/libSDL2-2.0.0.dylib" "$SDL_TARGET"
install_name_tool -change "/opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib" "@executable_path/../Frameworks/libSDL2-2.0.0.dylib" "$APP_EXECUTABLE"

if command -v codesign >/dev/null 2>&1; then
    codesign --force --deep --sign - "$APP_DIR"
fi

rm -f "$ZIP_PATH"
ditto -c -k --sequesterRsrc --keepParent "$APP_DIR" "$ZIP_PATH"

echo "Created app bundle:"
echo "  $APP_DIR"
echo "Created zip package:"
echo "  $ZIP_PATH"
