#!/bin/bash
# Replaces files of the dev preview, for the workflow "Dev preview". Those that have not been
# built this time stay like they are.
# usage: tools/updatepreview.sh ARTIFACTS OUTPUT_FOLDER COMMIT
# Afterwards, OUTPUT_FOLDER contains all files of the preview.
set -e
artifacts="$1" output="$2" commit="$3" prefix=UltimateStunts-dev-
export GH_REPO="${GH_REPO:-$GITHUB_REPOSITORY}"

"$(dirname "$0")/collectpackages.sh" "$artifacts" "$output" "$prefix"
cd "$output"
shopt -s nullglob
new=("$prefix"*)
if [ ${#new[@]} -eq 0 ]; then
  echo "There are no new packages"
  exit 0
fi

notes="The newest state of the development, commit $commit. These files are replaced after every successful build. Those for macOS come later than the others, and can be older."
if gh release view dev-preview >/dev/null 2>&1; then
  # The other files, also for the checksums
  gh release download dev-preview --pattern "$prefix*" --skip-existing
  sha256sum "$prefix"* >SHA256SUMS
  gh api -X PATCH "repos/$GH_REPO/git/refs/tags/dev-preview" -f sha="$commit" -F force=true --silent
  gh release edit dev-preview --notes "$notes"
  gh release upload dev-preview "${new[@]}" SHA256SUMS --clobber
else
  gh release create dev-preview "${new[@]}" SHA256SUMS --target "$commit" --prerelease --latest=false \
    --title "Dev preview" --notes "$notes"
fi
echo "replaced=true" >>"${GITHUB_OUTPUT:-/dev/null}"
