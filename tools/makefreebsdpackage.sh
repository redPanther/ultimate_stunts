#!/bin/sh
# Makes a package for FreeBSD: "pkg install ./FILE" installs it together with the libraries.
# usage, on FreeBSD: tools/makefreebsdpackage.sh BUILD_FOLDER FILE
set -e
build=$1 file=$2
source=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

DESTDIR="$work/stage" cmake --install "$build" --prefix /usr/local --strip
# For pkg, 1.0.0.a1 is older than 1.0.0.r1, and that is older than 1.0.0
version=$("$source/tools/version.sh" | sed 's/-dev/.a1/;s/-rc/.r/')

# The versions of this computer, because these are the ones that it has been built with
{
  cat <<END
name: ultimatestunts
version: "$version"
origin: games/ultimatestunts
comment: "Racing game with loopings, a remake of the DOS game Stunts"
desc: "A 3D racing game with loopings, ramps and a track editor. It can import tracks and cars of the original Stunts, but doesn't need it."
maintainer: https://github.com/redPanther/ultimate_stunts/issues
www: https://redpanther.github.io/ultimate_stunts/
prefix: /usr/local
licenselogic: single
licenses: [GPLv2]
categories: [games]
deps: {
END
  for library in sdl2 sdl2_image openal-soft libvorbis libglvnd; do
    pkg query '  %n: {origin: %o, version: "%v"}' "$library"
  done
  echo "}"
} > "$work/manifest"
(cd "$work/stage/usr/local" && find . -type f -o -type l | sed 's/^\.\///' | sort) > "$work/plist"

pkg create -M "$work/manifest" -p "$work/plist" -r "$work/stage" -o "$work/out"
mv "$work"/out/*.pkg "$file"
