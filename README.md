# Ultimate Stunts

A 3D racing game with loopings, ramps and a track editor, a remake of the DOS
classic *Stunts* (1990).

This repository continues the original project by CJP and others
([SourceForge](https://sourceforge.net/projects/ultimatestunts/), last state
0.7.8, SVN r300 of January 2017). The goal is to keep the game running on
today's systems, to modernize it and to develop it further.

There is also a [website with pictures](https://redpanther.github.io/ultimate_stunts/).

## Building (Ubuntu/Debian)

```bash
sudo apt install build-essential cmake pkg-config gettext \
  libsdl2-dev libsdl2-image-dev libgl-dev \
  libopenal-dev libvorbis-dev zlib1g-dev libdbus-1-dev
```

```bash
cmake -S . -B build
cmake --build build -j
```

Or let the script do it, and start the game:

```bash
./compile.sh run
```

It works on Linux, FreeBSD, macOS and Windows (MSYS2) and can also run the tests, install the game and
make packages. `./compile.sh help` shows everything, and the options can be combined, like
`./compile.sh clean ctest run`.

The programs only write errors to the console. Start them with `--debug` to see what they are doing, for example
`./compile.sh run --debug`. On Windows, the game and the track editor
write everything into the files `*-log.txt` in `%APPDATA%\.ultimatestunts`.

Without `libvorbis-dev` the game builds as well, but it has no music. `libdbus-1-dev` is only
needed to show what other music players play.

## Building (Windows)

Install [MSYS2](https://www.msys2.org/), and open its "UCRT64" shell:

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,pkgconf,SDL2,SDL2_image,openal,libvorbis,zlib}
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This makes a folder that also runs on computers without MSYS2:

```bash
cmake --install build --prefix ultimatestunts-windows --strip
tools/copydlls.sh ultimatestunts-windows
```

## Building (FreeBSD)

```sh
pkg install cmake ninja pkgconf sdl2 sdl2_image openal-soft libvorbis libglvnd dbus gettext-tools
cmake -S . -B build -G Ninja && cmake --build build
```

`tools/makefreebsdpackage.sh build ultimatestunts.pkg` makes a package.

## Building (macOS)

With [Homebrew](https://brew.sh/):

```bash
brew install cmake pkgconf dylibbundler
```

```bash
tools/buildmaclibraries.sh build-libraries
```

```bash
export MACOSX_DEPLOYMENT_TARGET=13.3 PKG_CONFIG_PATH="$PWD/build-libraries/lib/pkgconfig"
cmake -S . -B build && cmake --build build
```

```bash
tools/makemacapp.sh build UltimateStunts.dmg
```

makes a disk image for other Macs with macOS 13.3 or newer and the same kind of processor.

## Packages

GitHub builds the folder for Windows for every new pull request and every change of `main`: open the latest run in
[Actions](https://github.com/redPanther/ultimate_stunts/actions) and download the
artifact `ultimatestunts-...-windows-x64` (you have to be logged in). There are also an installer for
Windows (`windows-installer`, made with Inno Setup from `desktop/ultimatestunts.iss`), an AppImage for
Linux (`linux-x86_64`), a package for FreeBSD 15 (`freebsd-amd64`) and disk images for macOS (`macos-Apple`, `macos-Intel`). Settings and
results are in `~/.ultimatestunts`; on Windows in `%APPDATA%\.ultimatestunts`, together with
the messages of the programs.

The AppImage is one file that you can start without an installation. `--trackedit` starts the
track editor instead of the game, and `--server` the server. `tools/makeappimage.sh` makes it.

After every successful build of `main`, the workflow "Dev preview" replaces the test version on
the [website](https://redpanther.github.io/ultimate_stunts/#install); there is only the newest one.
The packages for macOS come from the workflow "macOS" and can be older, because GitHub has too few runners for it.

The changes since the last version are in [CHANGELOG.md](CHANGELOG.md).

How to make a release is in [doc/releasing.md](doc/releasing.md).

## Installing (Linux)

```bash
tools/install.sh
```

builds the game and installs it into `~/.local`, for the current user and without
administrator rights. The game and the track editor are then in the start menu. Results and
settings from playing in the project folder are copied once to `~/.ultimatestunts`; after
that, the installed game keeps its own. `tools/install.sh --uninstall` removes the game
again, but not your results.

For all users: `sudo cmake --install build` (into `/usr/local`).

## Installing (FreeBSD)

`pkg install ./UltimateStunts-freebsd15-amd64.pkg` installs the game together with its libraries. `pkg delete ultimatestunts`
removes it, but not your results in `~/.ultimatestunts`.

The icon is `desktop/ultimatestunts.svg`; `tools/makeicon.sh` makes the other pictures
from it.

## Running

From the project folder:

```bash
./build/bin/ustunts
```

| Program | Purpose |
|---|---|
| `ustunts` | the game |
| `ustuntstrackedit` | track editor |
| `ustunts3dedit` | editor for 3D models (command line) |
| `ustuntsserver` | server for network games |
| `ustuntsai` | empty placeholder, was meant to be an AI client |

## Languages

The game is available in English, German, French, Hungarian, Dutch and Brazilian
Portuguese. It asks for the language at the first start. You can change it at any time
in "Settings – Game", without a restart.

New texts in the code are written in English, in `_("...")`. `python3 tools/translations.py`
copies them to `po/`. Translate them in the `po/*.po` files, and run the script again.
A test makes sure that all languages are complete. All files and
texts are UTF-8. The font has the Latin, Greek and Cyrillic letters of the European languages;
`tools/makemenufont.py` makes it.

## Playing

The game starts with a demo race, until you press a key. In the main menu, your car stands
at the start of the selected track, and road signs lead to everything else. You choose tracks
from the air, and cars on a turntable with their data sheet. The curve in it is calculated
with the physics of the game.

**Pause** (P, or Start on a gamepad) stops the race and opens a player: go back to every
moment of the race, watch it from all cameras, and continue where you were. In a replay, you
continue from the moment that you have chosen, or press "Drive on" to take over the car that you see. The
other cars are driven by the computer then. Such a race doesn't count, but you can save its replay. If you don't want the demo or the 3D pictures
in the menu, switch them off in the settings.

- **Race:** put computer players, and friends at the same computer, on the starting grid, or drive a time
  trial alone. Choose the track, car, time of day and weather, and drive either for the best time or for
  **stunt points** within a time limit. "Network" on the same page is for races over a network.
- **Career:** start with $10,000, buy, repair and tune cars, win prize money, and climb
  through four leagues. Damage stays until you pay for the repairs.
- **Championship:** four cups with points, against five opponents. A championship in
  progress is saved.
- **Random tracks:** at the sign "Track". A computer player tests every new track before
  you get it.
- **Track editor:** in the same place, with a test drive at the press of a key (T).
- **Tracks of the original Stunts:** in the track selection, choose "Import" and a `.trk` file (or a `.tr2` file of Stunts Online),
  or a `.zip` file with one or more of them, for example from
  [ZakStunts](https://zak.stunts.hu/tracks). You can also drop the file onto the window there.
  Some special track pieces are replaced by similar ones. If there is a `.hig` file with the same name
  next to a track, the best time of the original is shown too.
- **Sharing tracks and tiles:** a `.zip` file can contain tracks together with new tiles for them.
  Import it in the same place. How to make such packages: [doc/packages.md](doc/packages.md).
- **Power gear:** switch it on in the settings, and this bug of the original is back: fast over a
  hill in the highest gear, the car forgets the air resistance and the grass.
- **Car packs:** choose "Import" in the car selection, or drop a `.zip` file onto the window there or
  in the main menu. It can contain many cars, and tracks too. How to make packs with cars for this
  game: [doc/packages.md](doc/packages.md).
- **Cars of the original Stunts:** in the same way, for example from
  [ZakStunts](https://zak.stunts.hu/cars). A car consists of `CAR....RES` and `ST....3SH` (or
  `.P3S`); the `.zip` file contains both. The model, colors, engine, gears, weight and grip are
  converted, but the cars don't drive exactly like in the original. The dashboard is
  the original one too, if `STDA....VSH` and `STDB....VSH` are there as well, but with real mirrors.
- **Game styles:** "Modern", "Retro" or "Pure 1990", at the top of the game settings or with F2 in the
  main menu. They set many settings at once, but not how the cars drive. "Pure 1990" has large pixels,
  always a clear day, and no map, mirrors, ghost car or other help. Your own settings are kept as "Custom".
- **Retro graphics:** in the graphics settings, choose this style for large pixels, plain colors and
  no shadows, as in the original. The instruments and menus stay sharp. The sounds are like on an
  old sound card then; "Sound style" in the sound settings changes that.
- **Music:** the line for messages shows the title when another song starts. You can put your own `.ogg` files into the
  folder `music` of the saved data; the title and artist come from their tags.
  On Windows 10 and newer, Linux and FreeBSD, it can also show what Spotify, a browser or another player plays: choose
  "Music from: Other programs" in the sound settings. F1 starts their next song.
- **Holidays:** at Christmas, New Year, Easter, April 1 and Halloween there is some decoration. "Holidays" in the game settings
  switches it off, or shows it every day.
- **Medals:** gold, silver and bronze in a race. A computer player sets the times for every track
  and car. They are shown after the race and in the list of the tracks.
- **Drivers:** everybody who plays on this computer has a profile with statistics, medals, a career and a
  championship. The first driver on the starting grid drives them, and can be changed there.
- **Track list:** the tracks are in groups: favorites, those of the game, your own ones, and every imported
  track pack. Tab changes the group, the space bar marks a favorite, F5 picks any track of the group.
  On a gamepad: LT and RT, X, and Y.
- **Ghost car:** in a time trial, your own best run on every track drives along, transparently (saved in
  the folder for saved data, separately for each driving model and for rain). With opponents, there is none.
- **Cockpits:** every car has its own. The key for the camera switches between the cockpit, only the gauges, and the views
  from outside.
- **Turn back time:** hold B (on a gamepad: D-pad down) in a race with one player, also after a crash.
  The race runs backwards for up to 20 seconds, and goes on from there. It gives no best time, medal or
  ghost any more then.

### Driving physics

There are four levels in "Settings – Game", each with its own best times:

| Level | |
|---|---|
| Classic | like in older versions, the cars almost never slide |
| Arcade | much grip, easy drifts |
| Sport (default) | realistic tires with driving aids |
| Simulation | no driving aids |

To drift, steer into the corner and pull the handbrake briefly. Dirt, ice and grass each
have their own grip.

### Corners

Yellow road signs warn of corners and stunts, with a speed that is safe for most cars. Blue signs
show the speed that a looping, a corkscrew or a gap needs. "Help in corners" in the same
settings brakes for you, or also helps you to steer. With the difficulty "Easy" it is on
from the start.

The co-driver at the top of the screen shows the next corner or stunt, its speed and its
distance. The frame gets yellow when it is time to brake, and red when you are too fast.
Before a junction, there is a second, smaller picture for the other way.

The signpost appears after a spin, next to the road or in the wrong direction: an arrow at the top, and
marks on the road.

Take the signs before a crest seriously: a car that comes loose from the road can't steer.
With "Feeling of speed" in the settings, you choose how much the view gets wider at high
speeds.

### Stunts

You get points for jumps, loopings, corkscrews, wall rides, drifts and spins in the air.
Several stunts in quick succession count as a combination, up to five times the points.
A bad landing gives no points. To turn in the air, hold the handbrake and steer (barrel
roll), or use the accelerator and the brake (flip). This doesn't work with the classic
driving physics.

## Controls

| | Keyboard (player 1) | Gamepad |
|---|---|---|
| Accelerate, brake / reverse | up, down arrow | RT, LT |
| Steer | left, right arrow | left stick or D-pad |
| Handbrake, in the air: turn | space | A |
| Back to the road | backspace | B |
| Turn back time (hold it) | B | D-pad down |
| Gear up, down | `.`, `,` | RB, LB |
| Change the camera | right shift | Y |
| Horn | enter | X |
| Pause, end the race | P, Esc | Start, Back |
| Full screen or window, also in menus | F11 | |

Everything can be changed in "Settings – Controls".

A key only steers as much as the corner needs, and more when it is held. "Easy steering with keys" in the
game settings switches this off. If it is still too hard, try "Help in corners" there.

In the track editor: a click or enter to place the tile, arrow keys to move, R to
rotate, Tab for the next tile, X to delete, C to take a tile, V for a view from above, G for the grid, and
the mouse wheel to zoom. The middle mouse button moves the view. With the
gamepad: A places, X rotates, Y selects the next tile, Back is undo, Start is a test
drive, and the right stick moves the camera.

## Tests

```bash
ctest --test-dir build -j
```

The code is C++20, and compiles without warnings with GCC and Clang. On GitHub, warnings
are errors; use `-DWARNINGS_AS_ERRORS=ON` for the same behavior on your computer.

`tools/format.sh` formats the code with clang-format, in the style of `.clang-format`:
tabs, and braces on their own lines.

The tests let the computer player drive without a window and faster than real time: on
every track and with every car. GitHub runs them for every new pull request and every change of `main`, once normally and once
with memory checks (ASan/UBSan), and on Windows.

## Structure

| Folder | Contents |
|---|---|
| `shared/` | basics: files, mathematics, configuration |
| `simulation/` | driving physics, collisions, game rules, network |
| `graphics/` | OpenGL renderer and menus |
| `ultimatestunts/`, `trackedit/`, `stunts3dedit/`, `stuntsserver/`, `stuntsai/` | the programs |
| `data/` | cars, tracks, textures, sounds, translations |
| `doc/` | [documentation](doc/README.md): track editor, cars, models, file formats, server, source code |

## License

GPL version 2, see [LICENSE](LICENSE). The origin of the game data, as far as it is known,
is in [data/licenses.txt](data/licenses.txt).
