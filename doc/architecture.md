# Source code

C++20, with SDL 2, OpenGL and OpenAL. How to build it is in the [README](../README.md); rules and commands for daily
work are in [AGENTS.md](../AGENTS.md).

## Folders

Every folder is a library or a program. A library only uses those above it:

| Folder | Library | |
|---|---|---|
| `shared` | `us_shared` | strings, vectors, files, configuration, zip files, languages |
| `simulation` | `us_simulation` | tracks, cars, physics, rules, computer players, network, replays. No graphics, so tests and the server use it alone |
| `graphics` | `us_graphics` | window, renderer, shaders, menus and widgets, gamepads |
| `trackedit` | `us_trackedit` | the track editor and the import of tracks. It is also a part of the game |
| `ultimatestunts` | | the game `ustunts`: menus, cameras, sound, the race on the screen |
| `stuntsserver` | | the server |
| `stunts3dedit` | | the editor for models |
| `stuntsai` | | an empty program |

Other folders: `data` (everything that the game loads), `po` (translations), `tests`, `tools` (scripts that make
data, packages and releases), `desktop` (icons, installer).

## Data objects

Everything that is loaded from a file is a `CDataObject`: tracks, tiles, materials, cars, textures, sounds. It
belongs to a `CDataManager`, which loads every file only once and deletes it later. An object loads what it needs
itself: the track loads its tiles, and they load their materials.

There are three managers, each with its own view of the same things:

| | |
|---|---|
| `CWorld` (`simulation`, global: `theWorld`) | the game itself: tracks, collision models, cars |
| `CGraphicWorld` (`graphics`) | models and textures |
| `CSoundWorld` (`ultimatestunts`) | sounds |

The last two load the objects of `CWorld` **in the same order**, so the same number means the same object. If you
load additional ones, do it after them.

`CDataFile` opens files: first in the folder of the player, then in that of the game, and in network games from the
server. It always writes into the folder of the player. `CLConfig` reads `.conf` files; `theMainConfig` has the settings.

## From the menu to the race

1. `main()` creates the window (`CGameWinSystem`) and the menus (`CGameGUI`), and calls `CGameGUI::start()`.
2. That is a loop: every page is a function, such as `viewMainMenu()`, that returns the name of the next page.
3. `playGame()` loads the race (`load()`), runs it with `CWinSystem::runLoop()`, and cleans up (`unload()`).
4. In every frame, `CUSCore::update()` is called. It calls `CGameCore::update()` for the game itself, and then
   updates cameras, picture and sound.

`CGameCore` is the game without a screen. `CUSCore` is derived from it. The steps of a game are described in
`simulation/gamecore.h`.

`CGameCore::update()`:

1. sets the time: `theWorld->m_LastTime` (0 is the start; it begins at about -3) and `m_Lastdt`
2. asks every `CPlayer` for its decision, which goes into the `CCarInput` of the car: `CHumanPlayer`, `CAIPlayerCar`
3. updates all simulations. In a local game, these are the physics, the rules, the replay and the ghost
4. counts places and stunts, and delivers messages

`CPhysics` divides the frame into steps of at most 5 ms (`simulation:dtmin`). In every step, the cars move
(`CCar::update`), and `CCollisionDetector` finds what they hit.

## Where is what?

| | |
|---|---|
| Driving, tires, engine | `simulation/car.cpp`, `carwheel.cpp`, `carengine.cpp`; the driving models in `handling.cpp` |
| Computer players | `aiplayercar.cpp`; their line over the track in `drivingline.cpp`; characters in `opponents.cpp` |
| Rules, damage, finish | `rulecontrol.cpp`, `carrulestatus.cpp` |
| Stunt points, medals, career | `stunts.cpp`, `medals.cpp`, `career.cpp`, `championship.cpp` |
| Turning back time | `CGameCore::goBack()`, `CUSCore::updateRewind()` |
| Import of the original's files | `shared/stuntsfile.cpp`, `simulation/carimport.cpp`, `trackedit/trackimport.cpp` |
| Packages | `trackedit/package.cpp` |
| Network | `udpnet`, `stuntsnet`, `clientnet`, `clientsim`, `netfilecontrol` in `simulation`; `stuntsserver` |
| Drawing a race | `ultimatestunts/gamerenderer.cpp`; light and shadows in `graphics/sceneshader.cpp`; "Retro" in `retro.cpp` |
| Gauges, map, messages | `graphics/dashboard.cpp`, `widecockpit.cpp`, `trackmap.cpp` |
| 2D shapes and text | `graphics/uidraw.h` |
| Menu pages | `ultimatestunts/gamegui.cpp`, `selectpage.cpp`, `scenemenu.cpp`, `startgrid.cpp`, `driverprofile.cpp`, `menuroad.cpp`, `settings.cpp` |
| Sound, music, radio | `ultimatestunts/sound.cpp`, `soundworld.cpp`, `music.cpp`, `mediaplayer.cpp`, `carradio.cpp` |

## Coordinates and units

SI units. x is east, y is up, z is south. The front of a car is at negative z. A tile is `TILESIZE` = 60 m wide, and a
level `VERTSIZE` = 18 m high. The track is stored as `m_Track[y + m_H * (z + m_W * x)]`.
