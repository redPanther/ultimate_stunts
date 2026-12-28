# Making a release

| Branch | For what |
|---|---|
| `main` | The next version. New features go here. Its version ends with `-dev`, and every build becomes the dev preview on the website. |
| `release/1.0.0` | Version 1.0.0 and its bug fixes. No new features. |
| `gh-pages` | The website. The workflows change its download links themselves. |

A release branch gets its name from the first version that is made from it. 1.0.1 comes from `release/1.0.0` too.

The version is in two lines of `CMakeLists.txt`, and `tools/version.sh` prints it:

| Version | `project(... VERSION ...)` | `VERSION_SUFFIX` |
|---|---|---|
| Development | 1.1.0 | `-dev` |
| Release candidate | 1.1.0 | `-rc1` |
| Release | 1.1.0 | (empty) |

## 1. Start the release branch

When all features of a version are in `main`, for example for 1.1.0:

```bash
git fetch
git switch -c release/1.1.0 origin/main
git push -u origin release/1.1.0
```

Then open a pull request for `main`, so that it is free for the next version:

- `CMakeLists.txt`: version 1.2.0 with the suffix `-dev`
- `CHANGELOG.md`: call the section "Unreleased" "1.1.0 – not released yet", and add a new, empty "Unreleased" above it

## 2. Fix bugs

- A bug in the coming version: open the pull request for the **release branch**, not for `main`.
- The release branch goes back into `main` from time to time, at the latest after every release; see step 5. So nothing has
  to be corrected twice.
- The CI runs for pull requests and merges of release branches as well. The dev preview only comes from `main`; to test
  the release branch, make a release candidate, or start the workflow "Build" for it and take the packages from there.

## 3. Prepare the version

One pull request for the release branch:

- [ ] `CMakeLists.txt`: the version. The suffix is `-rc1`, `-rc2` ... for a release candidate, and empty for the release.
- [ ] `CHANGELOG.md`: the section of the version gets its number and date. A release candidate has its own section.
- [ ] `doc/releases/VERSION.md`, for example `1.1.0-rc1.md`: the text of the release on GitHub. Take the last one as an
      example. The links to files and pictures contain the version, so change all of them.
- [ ] Run all tests: `./compile.sh ctest`, and once more with the sanitizers, as in `.github/workflows/build.yml`

Before a release (not a candidate), somebody has to play it: a race on Linux and on Windows, with keyboard and gamepad, a network
game between two computers, and the installer. The CI only sees that the programs start.

## 4. Publish

After the merge, start the workflow
[Release](https://github.com/redPanther/ultimate_stunts/actions/workflows/release.yml): "Run workflow", select the **release
branch**, and tick "publish". Or with the command line:

```bash
gh workflow run release.yml --ref release/1.1.0 -f publish=true
```

Without "publish", it is a rehearsal that only builds everything. A tag with the same number, such as `v1.1.0`, starts it too.

The workflow

1. checks that the version is new, and that its text is in `doc/releases/`. A `-dev` version has none, so it can't be released by mistake.
2. builds and tests all packages. macOS can take hours, because there are few computers for it, and the release waits for it.
3. makes the tag and the release on GitHub, with checksums. A release candidate becomes a prerelease.
4. puts the links on the website.

If only one job fails without a reason, start it again with "Re-run failed jobs". A version that is published never changes: if
something is wrong with it, make the next one.

Then look at the result: download a package, compare it with `SHA256SUMS`, and start it. Click on the links on the website and in the text
of the release.

## 5. Bring it back into `main`

```bash
git fetch
git switch -c merge-1.1.0 origin/main
git merge origin/release/1.1.0
```

- Conflicts in the version in `CMakeLists.txt`: keep the one of `main`.
- Conflicts in `CHANGELOG.md`: keep "Unreleased" of `main` at the top, and take the sections of the release branch below it.

Open a pull request for `main`, and merge it with a **merge commit**. With "squash", Git doesn't know that the changes are in `main`, and the same
conflicts come back the next time.

## Bug fixes for a released version

1.0.1 is made in the same way, from step 2 on, in `release/1.0.0`. Only do that until 1.1.0 is released: the
website and "Latest" on GitHub always show the release that was made last. After that, the old branch can be deleted;
the tags stay.
