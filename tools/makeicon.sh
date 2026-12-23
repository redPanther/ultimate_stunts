#!/bin/bash
# Makes all pictures of the icon from desktop/ultimatestunts.svg, and the logo of the menu.
# Needs rsvg-convert (librsvg2-bin) and convert (imagemagick).
set -e
cd "$(dirname "$0")/.."
mkdir -p desktop/icons
for size in 16 24 32 48 64 128 256; do
  rsvg-convert -w $size -h $size desktop/ultimatestunts.svg -o desktop/icons/$size.png
done
cp desktop/icons/128.png data/misc/icon.png # of the windows
# Fonts: Inter Display Black Italic (SIL Open Font License) and Z003 (URW)
rsvg-convert -w 2048 desktop/logo.svg | convert - -resize '2048x512!' data/misc/logo.png
convert desktop/icons/{16,24,32,48,64,128,256}.png desktop/ultimatestunts.ico # Windows
