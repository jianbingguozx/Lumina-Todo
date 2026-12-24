#!/usr/bin/env bash
set -euo pipefail

# Build and package Lumina Todo for Apple Silicon macOS (.dmg) locally on a Mac.
# Prerequisites: brew install cmake qt

VERSION="${1:-1.0.0}"
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v macdeployqt >/dev/null 2>&1; then
  if command -v brew >/dev/null 2>&1 && [ -d "$(brew --prefix qt)/bin" ]; then
    export PATH="$(brew --prefix qt)/bin:$PATH"
    export CMAKE_PREFIX_PATH="$(brew --prefix qt)"
  else
    echo "Error: Qt / macdeployqt not found. Install via: brew install cmake qt" >&2
    exit 1
  fi
fi

echo "==> Generating macOS .icns icon..."
rm -rf lumina.iconset
mkdir -p lumina.iconset
for sz in 16 32 128 256 512; do
  sips -z $sz $sz resources/lumina-todo-icon.png --out lumina.iconset/icon_${sz}x${sz}.png >/dev/null
  sz2=$((sz * 2))
  sips -z $sz2 $sz2 resources/lumina-todo-icon.png --out lumina.iconset/icon_${sz}x${sz}@2x.png >/dev/null
done
iconutil -c icns lumina.iconset -o resources/lumina-todo.icns
rm -rf lumina.iconset

echo "==> Configuring & building ARM64 Release v${VERSION}..."
cmake -S . -B build-macos \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64" \
  -DLUMINA_VERSION="${VERSION}"
cmake --build build-macos -j"$(sysctl -n hw.ncpu)"
ctest --test-dir build-macos --output-on-failure

APP="build-macos/Lumina Todo.app"
echo "==> Bundling Qt frameworks & ad-hoc signing..."
macdeployqt "${APP}" -always-overwrite
codesign --force --deep --sign - "${APP}"

echo "==> Creating DMG..."
rm -rf dmg_stage
mkdir -p dmg_stage dist
cp -R "${APP}" dmg_stage/
ln -s /Applications dmg_stage/Applications
cp LICENSE dmg_stage/LICENSE.txt

DMG_OUT="dist/Lumina-Todo_${VERSION}_macOS_arm64.dmg"
hdiutil create -volname "Lumina Todo" -srcfolder dmg_stage -ov -format UDZO "${DMG_OUT}"
rm -rf dmg_stage

echo "==> Done! Package created at: ${DMG_OUT}"
