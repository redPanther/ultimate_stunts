#!/bin/bash
# Copies the libraries of MSYS2 that the programs in a folder need into that folder.
# usage (in a shell of MSYS2): tools/copydlls.sh FOLDER
set -e
cd "$1"
# ldd can't see libraries that are loaded later: sdl2-compat needs SDL3
[ -f "$MINGW_PREFIX/bin/SDL3.dll" ] && cp -u "$MINGW_PREFIX/bin/SDL3.dll" .
# ldd also lists the libraries of the libraries
for file in *.exe *.dll; do ldd "$file"; done |
	sed -n "s|.*=> \($MINGW_PREFIX/bin/[^ ]*\) .*|\1|p" | sort -u |
	while read -r library; do cp -u "$library" .; done
