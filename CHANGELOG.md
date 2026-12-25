# Changelog

All notable changes of Ultimate Stunts, for players first. The newest version is at the top.

## Unreleased

### Security

Version 0.8.0 and all older ones have these problems, so please update before playing over a network.

- The server of a network game sent any file of the computer to anybody who asked for it. Now it only sends files of the game, and the client only saves such files. (#4)
- Damaged or malicious messages, models and tracks could crash the server and the clients, or end the game. They are refused now. (#6)
- One client that joined and then said nothing blocked the server forever. Now it is skipped after 30 seconds. (#6)
- Players could control the cars of others. The numbers of clients, players and downloads had no limits. (#6)
- The metaserver checks and escapes everything that it gets, and keeps its data outside the website. **It needs PHP 7 or newer and a folder for its data**, see the beginning of `metaserver.php`. (#6)

### Added

- Import of tracks of the original *Stunts*, also from zip files
- Import of cars of the original *Stunts*, with model, colors, engine and gears
- Brake lights on all cars, and rear lights at night, also in replays and network games (#5)
- Own volume for the engines (#5)
- Installer for Windows, next to the portable zip file (#1)
- Latin, Greek and Cyrillic letters of the European languages in all texts and names (#2)

### Changed

- All texts and files are UTF-8. Names in old settings and results are still read. (#2)
- The track map can be seen in every weather
- A track that can't be loaded leads back to the menu instead of ending the game (#6)

### Fixed

- Windows: pictures were missing if the folder of the game had letters like "ü" in its name. Needs Windows 10 version 1903 or newer. (#2)
- Hungarian: "ő" and "ű" instead of similar letters (#2)
- Server names with special characters in the list of online games, and answers of metaservers without a length (#6)

### Development

- GitHub builds new pull requests and `main`, but not every push any more. macOS has its own workflow, and the dev preview doesn't wait for it. (#1, #3)
- New tests: a race with the real server after an attack, file transfers, damaged files, UTF-8, and brake lights in replays. The actions of the workflows have fixed versions.

## 0.8.0 – 2026-12-23

The first release of the continuation on GitHub, see also the [release notes](doc/releases/0.8.0.md).

### Added

- Four driving models with a handbrake and drifts, and automatic or manual gearboxes
- Damage with visible dents, in five levels of difficulty
- Career with money, repairs and tuning in four leagues, championships and quick races
- Stunt mode with points and combinations
- Opponents with a character of their own, and a ghost car with your best time
- Pause with a replay of the race: go back to any moment, and drive on from there
- Slow motion of the best stunt
- Road signs, a co-driver, and optional help in corners
- Random tracks, each tested by a computer player
- Times of day, fog and rain
- Gamepads with vibration, in the race and in all menus
- Three new cars and eight new tracks
- Choice of the language at the first start
- Packages for Linux (AppImage), Windows and macOS

### Changed

- New graphics with shaders, shadows and a realistic sky
- New menus with a road and a demo race, and new pages for tracks and cars
- New computer player: it finishes 29 of 30 tracks instead of 5 of 22
- Track editor with mouse and gamepad, and a test drive at the press of a key
- Emblems of our own instead of the logos of car makers
- All translations are complete
- SDL2, CMake and C++20 instead of SDL 1.2 and Autotools

### Fixed

- Cars were launched into the air, sank into the ground or got invalid positions
- Many memory errors
- Broken sound files could stop the game

## 0.7.8 and older

The original project by CJP and others, until January 2017: see
[SourceForge](https://sourceforge.net/projects/ultimatestunts/).
