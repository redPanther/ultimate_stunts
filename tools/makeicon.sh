#!/bin/bash
# Makes all pictures of the icon from desktop/ultimatestunts.svg.
# Needs rsvg-convert (librsvg2-bin) and convert (imagemagick).
set -e
cd "$(dirname "$0")/.."
mkdir -p desktop/icons
for size in 16 24 32 48 64 128 256; do
  rsvg-convert -w $size -h $size desktop/ultimatestunts.svg -o desktop/icons/$size.png
done
cp desktop/icons/128.png data/misc/icon.png # of the windows
convert desktop/icons/{16,24,32,48,64,128,256}.png desktop/ultimatestunts.ico # Windows
