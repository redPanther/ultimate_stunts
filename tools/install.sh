#!/bin/bash
# Installs the game for the current user, with entries in the start menu.
# No administrator rights are needed.
#
# usage: tools/install.sh [--uninstall] [PREFIX]    PREFIX is ~/.local by default
set -e
uninstall=false
if [ "$1" = "--uninstall" ]; then
  uninstall=true
  shift
fi
prefix="${1:-$HOME/.local}"
home="$HOME/.ultimatestunts"
cd "$(dirname "$0")/.."

update_menu() {
  update-desktop-database -q "$prefix/share/applications" 2>/dev/null || true
  gtk-update-icon-cache -q -t "$prefix/share/icons/hicolor" 2>/dev/null || true
}

if $uninstall; then
  for program in ustunts ustuntstrackedit ustuntsserver ustunts3dedit; do
    rm -f "$prefix/bin/$program"
  done
  # Only if it really is the folder of the game
  if [ -f "$prefix/share/ultimatestunts/ultimatestunts.conf" ]; then
    rm -r "$prefix/share/ultimatestunts"
  fi
  rm -f "$prefix"/share/applications/ultimatestunts{,-trackedit}.desktop
  rm -f "$prefix"/share/icons/hicolor/*/apps/ultimatestunts.{png,svg}
  update_menu
  echo "Ultimate Stunts has been removed. Your settings and results are still in $home"
  exit
fi

cmake -S . -B build
cmake --build build -j"$(nproc)"
cmake --install build --prefix "$prefix" --strip >/dev/null

# Take over the results and settings from playing in this folder, but never overwrite any
if [ -d saveddata ] && [ ! -e "$home/saveddata" ]; then
  mkdir -p "$home"
  cp -r saveddata "$home/saveddata"
  echo "Your results have been copied to $home/saveddata"
fi
if [ -f ultimatestunts.conf ] && [ ! -e "$home/ultimatestunts.conf" ]; then
  mkdir -p "$home"
  data=$(grep '^datadir = ' build/ultimatestunts.conf)
  sed "s#^datadir = .*#$data#" ultimatestunts.conf > "$home/ultimatestunts.conf"
  echo "Your settings have been copied to $home/ultimatestunts.conf"
fi

update_menu
echo "Ultimate Stunts is installed: look for it in the start menu, or start $prefix/bin/ustunts"
