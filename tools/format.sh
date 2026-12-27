#!/bin/sh
# Formats the C and C++ source code with the style in .clang-format.
# usage: tools/format.sh [--check]
# Another clang-format than the one in the PATH: CLANG_FORMAT=/path/to/clang-format tools/format.sh
cd "$(dirname "$0")/.." || exit 1
if [ "$1" = "--check" ]; then options="--dry-run --Werror"; else options="-i"; fi
# uifontmetrics.h is generated
git ls-files '*.cpp' '*.h' '*.c' | grep -v uifontmetrics.h |
	xargs "${CLANG_FORMAT:-clang-format}" $options
