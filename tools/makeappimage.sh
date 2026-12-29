#!/bin/bash
# Makes an AppImage: one file with the game, that runs on most Linux systems without an installation.
# Build it on an old system, because it doesn't run on older ones than that.
# Needs: squashfs-tools
#
# usage: tools/makeappimage.sh BUILD_FOLDER OUTPUT.AppImage
# RUNTIME=FILE: the program at the beginning of every AppImage. Without it, only the folder
# BUILD_FOLDER/AppDir is made. Get it from https://github.com/AppImage/type2-runtime/releases
set -e
build="$1" output="$2"
source="$(cd "$(dirname "$0")/.." && pwd)"
dir="$build/AppDir"
rm -rf "$dir"
cmake --install "$build" --prefix "$dir/usr" --strip >/dev/null
rm -f "$dir/usr/bin/ustunts3dedit" # a tool for the command line

# All libraries, except for those that belong to the system: the C library, drivers, and the display.
# See https://github.com/AppImageCommunity/pkg2appimage/blob/master/excludelist
system='^(ld-linux.*|lib(c|m|dl|rt|pthread|resolv|util|nsl|anl|BrokenLocale|thread_db|cidn)|libstdc\+\+|libgcc_s'
system+='|libGL|libEGL|libGLX|libGLdispatch|libOpenGL|libGLESv2|libdrm|libgbm|libglapi|libwayland-client|libX11|libX11-xcb|libxcb|libxcb-dri[23]'
system+='|libasound|libjack|libpipewire-.*|libfontconfig|libfreetype|libharfbuzz|libexpat|libuuid|libz|libcom_err|libgpg-error'
system+='|libfribidi|libICE|libSM)\.so'
mkdir -p "$dir/usr/lib"
# Belongs to the system too, but many don't have it. The game can use libGL instead.
if ldd "$dir"/usr/bin/* | grep -q libOpenGL; then
  echo "The programs need libOpenGL, which many computers don't have" >&2
  exit 1
fi
ldd "$dir"/usr/bin/* | sed -n 's|.*=> \(/[^ ]*\) .*|\1|p' | sort -u | while read -r library; do
  if ! [[ "$(basename "$library")" =~ $system ]]; then cp -Lu "$library" "$dir/usr/lib/"; fi
done

cat >"$dir/AppRun" <<'EOF'
#!/bin/bash
# Without an argument, the game starts. --trackedit: the track editor, --server: the server for network games
here="$(dirname "$(readlink -f "$0")")"
export LD_LIBRARY_PATH="$here/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PATH="$here/usr/bin:$PATH"
# OpenAL would take JACK first. PipeWire offers that too, but then the sound is not connected to any loudspeaker.
export ALSOFT_DRIVERS="${ALSOFT_DRIVERS:-pulse,alsa,}"
program=ustunts
case "$1" in
  --trackedit) program=ustuntstrackedit; shift ;;
  --server) program=ustuntsserver; shift ;;
esac
exec "$here/usr/bin/$program" "$@"
EOF
chmod +x "$dir/AppRun"
# The entry has the folder of this computer in it
sed 's|^Exec=.*|Exec=ustunts|' "$dir/usr/share/applications/ultimatestunts.desktop" >"$dir/ultimatestunts.desktop"
rm -r "$dir/usr/share/applications"
cp "$source/desktop/icons/256.png" "$dir/ultimatestunts.png"
ln -s ultimatestunts.png "$dir/.DirIcon"

if [ -z "$RUNTIME" ]; then
  echo "Made $dir, but no AppImage, because RUNTIME is not set"
  exit
fi
mksquashfs "$dir" "$build/app.squashfs" -root-owned -noappend -no-progress -quiet -comp zstd -Xcompression-level 19
cat "$RUNTIME" "$build/app.squashfs" >"$output"
chmod +x "$output"
rm "$build/app.squashfs"
