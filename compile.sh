#!/bin/sh
# Builds the game on Linux, FreeBSD, macOS and Windows (in a shell of MSYS2), see usage()

usage()
{
	cat <<END

usage: ./compile.sh [clean] [asan] [ctest] [install|uninstall] [pack] [run|editor] [--debug]

 builds Ultimate Stunts in the folder "build". Additional options:

   clean     : remove the files of older builds first
   asan      : find memory errors: a slow build in the folder "build-asan"
   ctest     : run the tests; warnings of the compiler are errors
   install   : Linux: install for this user, without administrator rights
               FreeBSD: install for all users, into /usr/local
   uninstall : Linux: remove the installed game, but not the results
   pack      : make a package in the folder "packages": an AppImage (Linux),
               .pkg (FreeBSD), .dmg (macOS) or a folder (Windows)
   run       : start the game when everything has worked
   editor    : the same with the track editor
   --debug   : with "run" or "editor": show messages that help to find problems

 Ninja and ccache are used if they are installed (Ninja only for a new build
 folder: "clean" switches an existing one over).

 Other options for CMake: CMAKE_PARAMS="-DCMAKE_BUILD_TYPE=Debug" ./compile.sh
 The libraries that are needed are in README.md.

END
}

cd "$(dirname "$0")" || exit 1

CLEAN=false
ASAN=false
CTEST=false
INSTALL=false
UNINSTALL=false
PACK=false
PROGRAM=""
DEBUG=""

for arg in "$@"
do
	case "$(echo "$arg" | tr '[:upper:]' '[:lower:]')" in
		clean) CLEAN=true ;;
		asan) ASAN=true ;;
		ctest) CTEST=true ;;
		install) INSTALL=true ;;
		uninstall) UNINSTALL=true ;;
		pack | appimage) PACK=true ;;
		run) PROGRAM=ustunts ;;
		editor) PROGRAM=ustuntstrackedit ;;
		--debug) DEBUG=--debug ;;
		help | -h | --help) usage; exit 0 ;;
		*) echo "unknown option: $arg" >&2; usage >&2; exit 1 ;;
	esac
done

SYSTEM="$(uname)"
case "$SYSTEM" in
	MINGW* | MSYS*) SYSTEM=Windows ;;
esac

if $UNINSTALL
then
	[ "$SYSTEM" = "Linux" ] || { echo "uninstall only works on Linux" >&2; exit 1; }
	exec tools/install.sh --uninstall
fi
if $ASAN && { $INSTALL || $PACK; }
then
	echo "asan is only for tests, not for install or pack" >&2
	exit 1
fi

case "$SYSTEM" in
	Linux | Windows) JOBS="$(nproc)" ;;
	*) JOBS="$(sysctl -n hw.ncpu)" ;;
esac

BUILD=build
$ASAN && BUILD=build-asan
$CLEAN && rm -rf "$BUILD"

# Split into words on purpose
# shellcheck disable=SC2086
set -- $CMAKE_PARAMS

if [ ! -f "$BUILD/CMakeCache.txt" ] && command -v ninja >/dev/null
then
	set -- -G Ninja "$@"
fi
if command -v ccache >/dev/null
then
	set -- -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache "$@"
fi
if $ASAN
then
	FLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined"
	set -- -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_C_FLAGS=$FLAGS" "-DCMAKE_CXX_FLAGS=$FLAGS" "$@"
	# Leaks at the end are known and harmless
	export ASAN_OPTIONS=detect_leaks=0
fi
# The libraries of tools/buildmaclibraries.sh, for games that also run on other Macs
if [ "$SYSTEM" = "Darwin" ] && [ -d build-libraries ]
then
	export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-13.3}"
	export PKG_CONFIG_PATH="$PWD/build-libraries/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
fi

cmake -S . -B "$BUILD" "-DWARNINGS_AS_ERRORS=$($CTEST && echo ON || echo OFF)" "$@" || exit 1
cmake --build "$BUILD" --parallel "$JOBS" || exit 1

if $CTEST
then
	echo
	ctest --test-dir "$BUILD" --output-on-failure --parallel "$JOBS" || exit 1
	echo
fi

if $PACK
then
	mkdir -p packages
	case "$SYSTEM" in
		Linux)
			# The program at the beginning of every AppImage: a fixed version with a known checksum
			ARCH="$(uname -m)"
			export RUNTIME="$BUILD/appimage-runtime"
			case "$ARCH" in
				x86_64) SUM=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d ;;
				*) echo "pack only works on x86_64 computers with Linux" >&2; exit 1 ;;
			esac
			command -v mksquashfs >/dev/null || { echo "pack needs mksquashfs, from the package squashfs-tools" >&2; exit 1; }
			if ! echo "$SUM  $RUNTIME" | sha256sum -c --status 2>/dev/null
			then
				URL="https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64"
				if ! curl -fsSL --proto '=https' --proto-redir '=https' --retry 3 -o "$RUNTIME" "$URL" ||
					! echo "$SUM  $RUNTIME" | sha256sum -c --status
				then
					echo "download failed, or wrong checksum: $URL" >&2
					rm -f "$RUNTIME"
					exit 1
				fi
			fi
			FILE="packages/UltimateStunts-linux-$ARCH.AppImage"
			tools/makeappimage.sh "$BUILD" "$FILE" || exit 1
			;;
		FreeBSD)
			FILE="packages/UltimateStunts-freebsd$(uname -r | cut -d. -f1)-$(uname -p).pkg"
			tools/makefreebsdpackage.sh "$BUILD" "$FILE" || exit 1
			;;
		Darwin)
			FILE="packages/UltimateStunts-macos-$(uname -m).dmg"
			tools/makemacapp.sh "$BUILD" "$FILE" || exit 1
			;;
		Windows)
			FILE=packages/UltimateStunts-windows-x64
			rm -rf "$FILE"
			cmake --install "$BUILD" --prefix "$FILE" --strip >/dev/null && tools/copydlls.sh "$FILE" || exit 1
			;;
		*) echo "no packages for $SYSTEM" >&2; exit 1 ;;
	esac
	echo "Made $FILE"
fi

if $INSTALL
then
	case "$SYSTEM" in
		Linux) tools/install.sh || exit 1 ;;
		FreeBSD)
			SUDO=""
			[ "$(id -u)" -ne 0 ] && SUDO="$(command -v sudo || command -v doas)"
			$SUDO cmake --install "$BUILD" --strip || exit 1
			;;
		*) echo "install only works on Linux and FreeBSD; use pack here" >&2; exit 1 ;;
	esac
fi

# In this folder, so that it uses the data, settings and results of it
if [ -n "$PROGRAM" ]
then
	exec "./$BUILD/bin/$PROGRAM" ${DEBUG:+"$DEBUG"}
fi
