#!/bin/sh
# Shows the version of the game, like 1.0.0 or 1.0.0-rc1
# usage: tools/version.sh
cd "$(dirname "$0")/.." || exit 1
sed -n -e 's/^project(.*VERSION \([0-9.]*\).*/\1/p' -e 's/^set(VERSION_SUFFIX "\(.*\)").*/\1/p' CMakeLists.txt | tr -d '\r\n'
echo
