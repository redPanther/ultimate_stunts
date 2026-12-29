# Working on Ultimate Stunts

A 3D racing game with loopings and a track editor, a remake of *Stunts* (1990), in C++20. It should stay close to
the feeling of the original. It isn't based on the code of the original game, and nothing of that may be added.

- How the program works, and which file does what: [doc/architecture.md](doc/architecture.md)
- Formats of tracks, tiles and models: [doc/file-formats.md](doc/file-formats.md)
- Building on every system, and all features: [README.md](README.md)

## Commands

```bash
./compile.sh                  # build into build/
./compile.sh ctest            # build with warnings as errors, and run all tests (about a minute)
./compile.sh asan ctest       # the same with ASan and UBSan, in build-asan/ (slow)
./compile.sh run              # build and start the game
ctest --test-dir build -R '^handling$' --output-on-failure    # one test
python3 tools/translations.py                                 # after new texts
tools/format.sh               # format the code (needs clang-format)
```

Before you finish: all tests pass, and for changes in C++ also the tests with `asan` that belong to them.

## Rules for the code

- Simple English in names, comments, commits and documents.
- Tabs, and braces on their own lines; see `.clang-format`. All files are UTF-8.
- Classes begin with `C`, structs with `S`, enums with `e`, members with `m_`. One class per file, without the `C`.
- No `using namespace std`: write `std::`. Without it, `abs(x)` and `sqrt(x)` of a `float` can be other functions, and the
  cars drive a bit differently.
- Use what is there: `CString`, `CVector`, `CMatrix`, `CDataFile`, `CLConfig`, and `uidraw.h` for 2D drawing.
- New source files begin with the license header of the other files, and have to be added to `CMakeLists.txt`.
- Comments explain why, and only where it isn't clear from the code.
- Texts for the player: `_("Text")`. Then run `tools/translations.py`, translate the new entries in all `po/*.po`
  files, and run it again. The test `translations` fails if something is missing.
- Settings have a default in `ultimatestunts.conf.in`. Older files of players don't have new values, so the code has
  to work with an empty one.
- Changes that a player notices go into [CHANGELOG.md](CHANGELOG.md), into the section "Unreleased" at the top. Add it
  if it isn't there.

## Tests

They are in `tests/`, one program for each subject, and run without a screen. Most of them drive real cars: `CHeadlessGame`
is a game with a fixed time step. A test for a bug should fail without the fix; try that. A simple example is
`tests/rollbacktest.cpp`. `add_test_conf()` gives every test its own settings and folder, so it never touches the
files of the player.

To see something on a computer without a screen, from the project folder and without touching the files of the player:

```bash
export LIBGL_ALWAYS_SOFTWARE=1 ALSOFT_DRIVERS=null HOME=$(mktemp -d)
xvfb-run -s "-screen 0 1280x720x24" sh -c './build/bin/ustunts & sleep 15; import -window root picture.png; kill $!'
```

Changes that can be seen need such a look: also with "Retro" graphics, in split screen, and with both a wide and a
small window.

## Traps

- **Order of objects:** `CGraphicWorld` and `CSoundWorld` use the numbers of `CWorld`. Load additional objects after the
  common ones.
- **Files from others:** tracks, cars, packages, replays, pictures and network messages can be damaged or malicious. Check
  sizes, numbers and paths before you use them, as `package.cpp` and `glbfile.cpp` do.
- **Older files:** replays, ghosts and network messages only get new values at the end. Best times, ghosts and medals
  depend on how the cars drive, so changes of the physics or of a car need a good reason. Run `performance`
  before and after.
- **Frame rate:** `m_Lastdt` is different in every frame. Nothing may depend on the number of frames.
- **Other systems:** Clang (FreeBSD, macOS) rejects `fabsf()` with a `double`; use `fabs()`. MinGW needs every
  standard header that a file uses, such as `<algorithm>` and `<cstdint>`. Windows has other paths and no `/tmp`.
- **Generated files:** many files in `data/` come from scripts in `tools/` (`make*.py`). Change the script, and
  run it.
- **Licenses:** new pictures, sounds and models need a free license that fits to the GPL, and an entry in
  `data/licenses.txt`. Files of the original Stunts, and cars that others have made for it, don't belong into the repository.

## Git and GitHub

- Work on a branch, and open a pull request for `main`. One subject for each, and not one on top of another.
- Bug fixes for a version that is about to be released go to its branch instead, such as `release/1.0.0`. It gets no new
  features.
- The CI runs when a pull request is opened and after the merge, but **not** for later pushes. Start the workflow
  "Build" by hand then: `gh workflow run build.yml --ref BRANCH`.
- Don't wait for the workflow "macOS": there are very few computers for it.
- The version is in `CMakeLists.txt`. How to make a release is in [doc/releasing.md](doc/releasing.md).
- The website is the branch `gh-pages`. The workflows change its download links themselves.
