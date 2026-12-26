#!/bin/bash
# Collects the packages that the workflows "Build" and "macOS" have made, for a release or the
# preview. Packages that are not there are left out.
# usage: tools/collectpackages.sh ARTIFACTS OUTPUT_FOLDER PREFIX
set -e
shopt -s nullglob
mkdir -p "$2"
artifacts="$(cd "$1" && pwd)" output="$(cd "$2" && pwd)" prefix="$3"
for file in "$artifacts"/linux-x86_64/*.AppImage "$artifacts"/macos-*/*.dmg "$artifacts"/freebsd-amd64/*.pkg \
  "$artifacts"/windows-installer/*.exe; do
  name=$(basename "$file")
  mv "$file" "$output/$prefix${name#UltimateStunts-}"
done
cd "$artifacts"
for folder in ultimatestunts-*-windows-x64; do
  mv "$folder" UltimateStunts
  zip -qr9 "$output/${prefix}windows-x64.zip" UltimateStunts
done
cd "$output"
files=("$prefix"*)
if [ ${#files[@]} -gt 0 ]; then sha256sum "${files[@]}" >SHA256SUMS; fi
ls -la
