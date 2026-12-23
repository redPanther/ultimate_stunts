#!/bin/bash
# Builds the libraries of the game for the macOS package, in FOLDER. Those of Homebrew are not
# suitable: they need the newest macOS, have many dependencies, are not available for Macs with
# an Intel processor, and their SDL2 only works together with an SDL3.
#
# usage: tools/buildmaclibraries.sh FOLDER
# Then: export MACOSX_DEPLOYMENT_TARGET=13.3 PKG_CONFIG_PATH=FOLDER/lib/pkgconfig
set -e
mkdir -p "$1"
prefix="$(cd "$1" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-13.3}"
jobs="$(getconf _NPROCESSORS_ONLN)"

# library NAME REPOSITORY COMMIT [CMAKE_ARGUMENT]...
library() {
  local name="$1" repository="$2" commit="$3"
  shift 3
  git init -q "$work/$name"
  git -C "$work/$name" fetch -q --depth 1 "https://github.com/$repository" "$commit"
  git -C "$work/$name" checkout -q FETCH_HEAD
  # Old versions of vorbis are not made for CMake 4
  cmake -S "$work/$name" -B "$work/$name-build" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_INSTALL_NAME_DIR="$prefix/lib" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DBUILD_SHARED_LIBS=ON "$@"
  cmake --build "$work/$name-build" -j "$jobs"
  cmake --install "$work/$name-build"
}

pictures() {
  library sdl libsdl-org/SDL 5d249570393f7a37e037abf22cd6012a4cc56a71 `# 2.32.10` \
    -DSDL_STATIC=OFF -DSDL_TEST=OFF
  # Only PNG and JPEG, with the decoder that is part of SDL_image
  library sdl_image libsdl-org/SDL_image 12cb2e40330d256d9b1329647be8f366546d715c `# 2.8.12` \
    -DSDL2IMAGE_SAMPLES=OFF -DSDL2IMAGE_TESTS=OFF -DSDL2IMAGE_BACKEND_STB=ON \
    -DSDL2IMAGE_BACKEND_IMAGEIO=OFF -DSDL2IMAGE_AVIF=OFF -DSDL2IMAGE_JXL=OFF \
    -DSDL2IMAGE_TIF=OFF -DSDL2IMAGE_WEBP=OFF
}

music() {
  library ogg xiph/ogg be05b13e98b048f0b5a0f5fa8ce514d56db5f822 -DBUILD_TESTING=OFF # 1.3.6
  library vorbis xiph/vorbis 0657aee69dec8508a0011f47f3b69d7538e9d262 # 1.3.7
}

sound() {
  library openal kcat/openal-soft b2c48f7718ef3fcf67921a8b6534c4914e328970 `# 1.25.2` \
    -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF
}

# At the same time; the messages are only interesting if something fails
parts=(pictures music sound) pids=()
for part in "${parts[@]}"; do
  (set -e; "$part") > "$work/$part.log" 2>&1 &
  pids+=($!)
done
failed=false
for i in "${!parts[@]}"; do
  if ! wait "${pids[$i]}"; then
    echo "Building the libraries for ${parts[$i]} failed:" >&2
    tail -n 60 "$work/${parts[$i]}.log" >&2
    failed=true
  fi
done
if $failed; then exit 1; fi
ls "$prefix/lib"
