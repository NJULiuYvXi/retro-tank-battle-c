#!/bin/sh
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
APP_NAME="Retro Tank Battle"
APP_DIR="$ROOT_DIR/dist/$APP_NAME.app"
DMG_ROOT=$(mktemp -d "$ROOT_DIR/dist/dmg-root.XXXXXX")
DMG_PATH="$ROOT_DIR/dist/$APP_NAME-mac-arm64.dmg"

cleanup() {
    rm -rf "$DMG_ROOT"
}

trap cleanup EXIT INT TERM

cd "$ROOT_DIR"
make app

cp -R "$APP_DIR" "$DMG_ROOT/"
ln -s /Applications "$DMG_ROOT/Applications"

rm -f "$DMG_PATH"
hdiutil create \
    -volname "$APP_NAME" \
    -srcfolder "$DMG_ROOT" \
    -format UDZO \
    -ov \
    "$DMG_PATH"

echo "Created dmg package:"
echo "  $DMG_PATH"
