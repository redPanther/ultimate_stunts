#!/bin/sh
# Updates po/ and data/lang/; see tools/translations.py
exec python3 "$(dirname "$0")/tools/translations.py" "$@"
