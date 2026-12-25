#!/bin/bash
# Collects the packages that the workflow "Build" has made, for a release or the preview.
# usage: tools/collectpackages.sh ARTIFACTS OUTPUT_FOLDER PREFIX
set -e
mkdir -p "$2"
artifacts="$(cd "$1" && pwd)" output="$(cd "$2" && pwd)" prefix="$3"
for file in "$artifacts"/linux-x86_64/*.AppImage "$artifacts"/macos-*/*.dmg \
  "$artifacts"/windows-installer/*.exe; do
  name=$(basename "$file")
  mv "$file" "$output/$prefix${name#UltimateStunts-}"
done
cd "$artifacts"
mv ultimatestunts-*-windows-x64 UltimateStunts
zip -qr9 "$output/${prefix}windows-x64.zip" UltimateStunts
cd "$output"
sha256sum "$prefix"* >SHA256SUMS
ls -la
