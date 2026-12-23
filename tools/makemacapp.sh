#!/bin/bash
# Makes a disk image with the game for macOS. Only works on a Mac.
# Needs: brew install dylibbundler
#
# usage: tools/makemacapp.sh BUILD_FOLDER OUTPUT.dmg
set -e
build="$1" output="$2"
source="$(cd "$(dirname "$0")/.." && pwd)"
stage="$build/package"
app="$stage/Ultimate Stunts.app"
rm -rf "$stage"
cmake --install "$build" --prefix "$stage" --strip >/dev/null

# The icon
icons="$build/ultimatestunts.iconset"
mkdir -p "$icons"
for size in 16 32 128 256; do
  cp "$source/desktop/icons/$size.png" "$icons/icon_${size}x$size.png"
done
cp "$source/desktop/icons/32.png" "$icons/icon_16x16@2x.png"
cp "$source/desktop/icons/64.png" "$icons/icon_32x32@2x.png"
cp "$source/desktop/icons/256.png" "$icons/icon_128x128@2x.png"
iconutil -c icns "$icons" -o "$app/Contents/Resources/ultimatestunts.icns"

# The libraries, with their own libraries
arguments=()
for program in "$app"/Contents/MacOS/*; do arguments+=(-x "$program"); done
dylibbundler -b -of -cd "${arguments[@]}" -d "$app/Contents/Frameworks/" -p @executable_path/../Frameworks/ \
  -s "$(brew --prefix)/lib"
# Loaded by its name while running: sdl2-compat needs SDL3
if [ -f "$(brew --prefix)/lib/libSDL3.0.dylib" ] && [ ! -f "$app/Contents/Frameworks/libSDL3.0.dylib" ]; then
  cp -L "$(brew --prefix)/lib/libSDL3.0.dylib" "$app/Contents/Frameworks/"
  chmod u+w "$app/Contents/Frameworks/libSDL3.0.dylib"
  install_name_tool -id @executable_path/../Frameworks/libSDL3.0.dylib "$app/Contents/Frameworks/libSDL3.0.dylib"
fi

if otool -L "$app"/Contents/MacOS/* "$app"/Contents/Frameworks/* | grep -E '^\s+(/opt/homebrew|/usr/local)'; then
  echo "These libraries are not in the application" >&2
  exit 1
fi

# Without a certificate of Apple, but Macs with an M processor don't start programs without any signature
codesign --force --deep --sign - "$app"
codesign --verify --deep "$app"

ln -s /Applications "$stage/Applications"
rm -f "$output"
for attempt in 1 2 3; do # sometimes, the system still uses a file
  hdiutil create -volname "Ultimate Stunts" -srcfolder "$stage" -format UDZO -ov "$output" && break
  sleep 5
done
[ -f "$output" ]
