#!/bin/bash
# Puts new links on the website. Tries it again if somebody else has changed it meanwhile.
# usage: tools/publishsite.sh MESSAGE WEBSITE [ARGUMENTS OF updatesite.py AFTER WEBSITE]...
set -e
message="$1" website="$2"
shift 2
tools="$(cd "$(dirname "$0")" && pwd)"
git -C "$website" config user.name "github-actions[bot]"
git -C "$website" config user.email "41898282+github-actions[bot]@users.noreply.github.com"
for attempt in 1 2 3 4 5; do
  git -C "$website" fetch -q origin gh-pages
  git -C "$website" reset -q --hard FETCH_HEAD
  "$tools/updatesite.py" "$website" "$@"
  if git -C "$website" diff --quiet; then exit 0; fi
  git -C "$website" commit -qam "$message"
  if git -C "$website" push -q origin HEAD:gh-pages; then exit 0; fi
  sleep $((5 * attempt))
done
exit 1
