# Changelog

All notable changes of Ultimate Stunts, for players first. The newest version is at the top.

## Unreleased

This will be version 1.2.0.

## 1.1.0 – not released yet

### Added

- **Game styles:** "Modern", "Retro", or "Pure 1990" with clear days, and without map, mirrors, ghost car and other help. One setting at the top of the game settings, or F2 in the main menu, changes everything at once. Your own settings are kept as "Custom". The cars always drive the same, so best times and medals stay.
- **Drive on from a replay**, like in the original Stunts: pause a replay at any moment, and choose "Drive on". You get the car in the picture, and the computer drives the others. If it has already crashed there, you start some seconds earlier. Such a race gives no best time, but its replay can be saved.
- **Hills, valleys and lakes in the track editor:** "Raise" and "Lower" change the land under the cursor, and make the slopes and shores around it. Straight roads go up and down with it, and there are no holes. (Shift + Page up, Shift + Page down)
- **Winter:** any track can be covered with snow. Switch it on in the track editor, "Scenery", "Season". When it rains there, snow falls. The track "icerun" and random tracks with the landscape "Ice" are in winter now. They drive as before, so best times, ghosts and medals stay.
- Two new backgrounds, mountains with snow and a desert, for imported and random tracks. Before, a desert had a lake behind it. Import tracks again that you already have.
- **The Blitz GT sounds like an electric car:** a whine that gets higher with the speed, louder with more gas, and a howl while braking. It has only one gear now, and is as fast as before.
- Own cars get this sound too, with `electric = true` in their file. (See [Making packages](doc/packages.md).)
- **A rear mirror in every car:** when you see the road from inside the car, it hangs at the upper edge. Before, only imported cars had mirrors, and they lost them when the window was too wide or too narrow for their dashboard. It is only there when other cars take part. You can switch it off in the graphics settings, "Rear mirrors".
- **A better view in the track editor:** a map from above (key V), thin lines between the tiles (key G), and the middle mouse button moves the view. On the map, the left button does that too.
- **Building tracks is faster:** the chosen tile follows the mouse in the track editor, and one click places it. X removes what is under the mouse and leaves grass there instead of a hole, and C takes the tile under the mouse to place it again. The keys 0 to 9 choose the most common tiles. "Raise", "Lower", "Combine" and "Delete" are tools now: choose one, and click at the places. (See [Track editor](doc/track-editor.md).)
- Track editor, "Scenery": choose the clouds and the background from a list with pictures, instead of typing the name of a file. Your own pictures can be there too. (See [Track editor](doc/track-editor.md).)
- Two new kinds of clouds for tracks: thin veil clouds, and the white heaped clouds of a summer day.
- A new setting of the server program, `readyTimeout`: how long a race waits for somebody who doesn't answer. (See [Playing over a network](doc/network.md).)
- **Starting grid:** "Race" in the main menu shows six places at the start. Click on computer players and drivers to let them take part, and click again to remove them. Alone, it is a time trial. Everybody stays in the list, so you don't have to set them up again. The track, car, rules and network game are there too, and "Drive!" starts the same race again.
- **Six opponents with faces**, as in the original Stunts: Bernie, Otto, Joe, Cherry, Helen and Skid. Each of them drives differently: Otto is afraid of heights, for example, and Joe is careful on straight roads. You can add your own ones. There is a picture of all of them in the credits.
- **A profile for every driver:** races, wins, distance, medals, and how often each opponent was faster or slower. Every driver has own medals, an own career and an own championship now, so friends can play on the same computer. "Drivers" in the main menu, then "Profile". What you have reached so far belongs to your first driver; the statistics start from zero.
- **Splash!** When a car falls into the water, the engine stops. The car swims for a moment, fills up with water, and gets damaged more and more. When it is full, it is back on the road; you can do that earlier with the key for it. In the style of 1990, with the difficulty "Classic", or without "Back to the road", this is the end of the race, as in the original Stunts: you only see the water rise in the windscreen. Before, one could drive on at the ground of a lake.
- **Hard landings damage the car,** and landing on the roof or on the side even more. Before, a car could fall from any height without a scratch. Normal jumps do almost nothing. If the difficulty is "Classic", a very hard landing wrecks the car.
- **More vibration of the gamepad:** a short one at landings, and a weak one on grass and along a wall. Before, only collisions could be felt.
- A red warning light blinks where the divider of a highway ends, as in the original Stunts. It is bright at night too.
- After a race, you see your average speed, top speed and number of jumps, and the speed of the accident if the car was wrecked, as in the original Stunts.
- **Tracks of Stunts Online:** the import can read `.tr2` files now, also in `.zip` files and in the track editor. Roads, stunts, water, buildings and simple hills are taken over. What this game can't do yet is replaced or left out, and you get a message about it.
- **Parked cars** as a decoration beside the road, alone or in a car park. You find them in the track editor at "Buildings and plants". Some tracks of the original Stunts have such cars, and the import takes them over now; before, it only complained about them. Import these tracks again that you already have.
- A warning before the race if your car can't finish the track, for example because it is too slow for a ramp. You can choose another car then, or drive anyway. In the career, tuning and damage of your car count too. In a championship, you keep your points with the other car.
- **A real cockpit for the F1 car,** like the one of the original Stunts: the body in the color of your car, a round wheel with a blue mark, a large engine speed meter, and numbers for speed and gear. It fills wide screens too. With "Retro" graphics, it has few colors and large pixels.
- **A cockpit for the Ferrari F40 too:** a board with grey felt, two fenders in the color of your car, a wheel that turns, and an open gate for the gears. Its knob moves through the gate when the gear changes, as in the original Stunts, and the turbo meter follows the gas.
- **A cockpit for the Porsche 928:** the two round headlights in the bonnet, all meters in one wide oval, a wheel with four spokes, and doors with the checkered "Pasha" cloth of the seventies.
- **A cockpit for the Jeep,** like an old one: a board of metal in the color of your car, a thin wheel with spokes of wire, a flat bonnet, and a second lever for four driven wheels.
- **A cockpit for the T Ford** with wood and brass: two lamps and a thermometer on the radiator in front of you, and a lever for the gas under the wheel, because these cars had no pedal for it. It moves with your gas.
- **Cockpits for five more cars:** the Blitz GT with a wide screen and a bar that shows its power, the Subaru Impreza as a rally car with a cage and a trip computer, the Dune Fox with its tubes and front wheels in the open, the LEGO car made of bricks, and the Monster Truck with a blower through the bonnet and a large red button.
- **Now every car has its own cockpit for wide screens:** the Alfa Romeo, Allard, Aston Martin, Chrysler, Countach, Diablo, Ferrari 512 BB, Ferrari Spider, Frazer Nash, both Maseratis, the Porsche 911, and the Superfast F1 mod. They replace the old ones with photos, and have few colors with "Retro" graphics too.
- **Two views inside the car:** the cockpit, and only the gauges, which leave more of the road visible. The key for the camera switches between them. Cars without a cockpit for wide screens still show only the gauges there.
- A high fence stands around the whole track, as in the original Stunts. Before, cars stopped at an invisible wall.
- A new song, "Race against the machine".
- **F11 switches between full screen and window,** everywhere: in menus, in a race, and in the track editor. The window gets its old size and place back.
- A new track, "default_1990": the default track of the original Stunts, rebuilt.

### Changed

- Messages and questions are only as high as their text needs.
- The signs "Car" and "Track" in the main menu have changed places: the car is on the left and the track on the right, as in the original Stunts. The arrow keys fit to it.
- The main menu always starts with "Drive", also when you come back from another menu.
- A click in the track editor doesn't move the view any more. So you can really click at the same place again to put the tile there.
- The opponents Nina, Marek, Lucia, Jonas and Aiko are gone; the new ones take their places in the career and the championship.
- "Quick race", "Players" and "Network game" are one page now, the starting grid. The championship doesn't replace your selected opponents any more.
- Best times and medals can be told apart now: best times are for all cars, but every car has its own medals. After a race, while loading, and in the list of tracks, you see which car the medals are for. After a race, you also see how much time is missing for the next medal.
- A collision with another car or something else made of metal sounds dull, like a dent in a car body. Before, it sounded like a laser. With "Retro" sounds too.
- A new sound for an accident that wrecks the car, with breaking glass. With "Retro" sounds, it is the same accident from an old sound card.
- **One line for messages** below the clock or the mirror shows split times, penalty time, what the opponents say, and the title of a new song. Before, they were at different places, and the song was in a car radio in front of the steering wheel. What you have to see at once, such as "Wrong way!", is still large in the middle.
- The Blitz GT has a second screen in its cockpit, for these messages and for the song that is playing. Other cars can get one too, see [Cars](doc/cars.md).
- The title of a song shows "Lyria" as the artist of the songs that were made with this music generator.
- All songs are about equally loud now. Before, "So" was much quieter than the others, and "ReInvented" louder.
- The windscreen of a wrecked car really looks broken now: a net of cracks around one place, and pieces of glass that shift what is behind them. It is different after every crash; before, it was always the same picture.
- With the "Retro" graphics, the landscape at the horizon has many small spots of color, like the painted one of the original Stunts. Before, it consisted of a few plain areas.
- With the "Retro" graphics, roads have a yellow line in the middle and no white lines at the sides, as in the original Stunts.
- The "Retro" graphics are sharper: finer edges on roads, curbs and lines, also far away, and smaller pixels in large windows with the size "medium".
- The colors of the "Retro" graphics are closer to the original Stunts: dark green grass, light green hills, beige walls, and no gravel beside the road. Curbs have clean edges, and nothing is almost black any more, such as the masts of bridges.
- With the "Retro" graphics, a clear day has the turquoise sky and the white clouds of the original Stunts.
- With the "Retro" graphics, a white arrow shows the way back to the road, as in the original Stunts. "Pure 1990" has it too.
- The small bar that showed the way to the finish is gone. The track map shows it anyway.
- The road signs that warn of corners and stunts are yellow diamonds now, as in the original Stunts. Before, they were red triangles.
- The car radio comes up at the lower edge, between the gauges. Before, it was at the left side, and hid the road in left corners.
- New pictures for three backgrounds: the lake, the city, and the bay with palm beaches. Nobody knew who had made the old ones, and under which license.
- New pictures for the grass, the pine trees, the clouds of the simple sky, and what cars reflect in the menu, for the same reason. The cars reflected the inside of a café.
- The game, the track editor and the server only write errors to the console. Start them with `--debug` to see all messages, for example when you report a problem.
- The ramps of bridges have purple masts and cables at both sides, as in the original Stunts. The upper half of their road is a grid.
- Loopings, corkscrews and pipes consist of the same steel grid now as the ramps of bridges. Only the lowest part of a looping is still a normal road. They drive as before.
- **Grass and sand slow down every car**, and more at high speed, so shortcuts beside the road don't pay off any more. Before, fast cars even got faster on grass, and the jeep and the Impreza hardly noticed it. Slow cars get back to the road as before, and dirt and ice drive as before. Best times that somebody drove across the grass are hard to beat now. The driving model "Classic" stays as it was.
- **The finish only counts in the right direction**, and only if not more than a quarter of the track is missing. Before, somebody who fell from a bridge next to the start and rolled back over the line had finished, with two minutes of penalty time. A message tells you now when too much is missing, and you can go back to where you left the track. Smaller shortcuts give penalty time as before.
- The ghost car only drives in a time trial, when you are alone on the track. With opponents, in the championship and in the career, there is none. A new best time there still counts for the ghost.
- The gate of the gears comes up from below when the gear changes, and disappears again, as in the original Stunts. It stays while the car stands, and in reverse.
- **Opponents have fewer accidents.** They get over gaps and through loopings also when a corner or an accident has made them slow, leave each other more room there, and don't swing from one side of the road to the other any more. Before, a whole field could be wrecked on difficult tracks, such as many of the original Stunts. They are about as fast as before.

### Fixed

- The track editor can open tracks again that aren't finished yet. Before, it could save them, but opening one ended the whole game. A damaged file gives a message and a new track now.
- You can land on the tunnel on flat land and drive on its roof. Before, cars sank through it after a moment, or got stuck on it.
- Bridges have ground, walls and a ceiling inside. Before, a car that drove under a ramp into the hollow body of a bridge fell out of the world, and one could look and drive through the walls from there.
- A car that drove perfectly straight could become a ghost in rare cases, and drive through walls and other cars.
- **Lakes of imported Stunts tracks have shores at all sides,** so you can drive out of the water again. Before, there was a gap between the land and the water, and cars could fall under the land. Import tracks again that you already have. For the track editor, there are tiles for ponds and channels now.
- Corkscrews, loopings and other large parts of imported Stunts tracks are complete when they stand in a lake. Before, water replaced a part of them: one half of a corkscrew, for example, so that a wall blocked the road. Import tracks again that have this problem.
- Straight roads through the lakes of imported Stunts tracks stand on a narrow causeway now, with water directly beside them, as in the original Stunts. Before, there was a wide strip of land that cut the lake into pieces. You find the causeways in the track editor too, at "Bridges and tunnels". Import tracks again to get them.
- **Lakes in the picture of a track** when you select it: they were hidden below a very large meadow. Around the track there are only the colors of the sky now, as in the track editor.
- Water has the same color everywhere, in the track editor too. Before, lakes were dark near the camera and gray further away, and their middle was brighter than the shore.
- No dark and bright rays any more on water and wet roads that went out from the middle of the picture. Water reflects the sky there now.
- Water is dark at night, and has a color that fits to the evening and the rain. Before, it always reflected the blue sky of the day.
- The red boards in corners stand higher behind walls, for example on bridges. Before, the wall hid a part of them.
- The F1 car has a speedometer now. It was the only car without one.
- The main menu has its landscape again when the selected track isn't finished yet. And "Drive!" says why such a track can't be used; before, nothing happened.
- A track whose picture of the sky is missing has the normal clouds now, instead of a black sky.
- When you moved the time in a replay, the cars were shown where they had been almost half a second before.
- Cars rocked all the time in the spirals that go up like in a parking garage. Their road is smooth now.
- Banked corners shook fast cars, because they consisted of a few large plates with a sharp bend in the middle. They are round and smooth now, and so is the road before and after them.
- The clouds that a track has chosen can be seen with the realistic sky too. Before, all tracks had the same ones there.
- Thin lines and dots don't flash any more between two parts of the road.
- The roads fit together at more places: no small islands in the wide corner with a split (track "default_1990"), no jumps in the lines of left-right corners, wide bridges and double roads, and no green stripe beside wide corners. At every split, the lines of the side road go on where those of the main road end; before, they jumped by up to 11 metres. A bit of old writing on the road there is gone.
- At the finish, the game only says that others are still driving when that is true. Before, it also did when you were alone.
- Loopings are round now. Before, they had 32 flat plates, and shook fast cars.

## 1.0.0 – 2026-12-29

See also the [release notes](doc/releases/1.0.0.md). This is what has changed since 1.0.0-rc4. Everything else that is new since 0.9.0
is in the sections of the release candidates below.

### Added

- Two new songs, "Horizon" and "Turbo Circuit". The intro always has "Horizon", and the menu has "Stunts" by Yllusion. In a race and in the track editor, the radio plays all songs. F1 starts another one, also in the menu.

### Fixed

- Road signs at the entrance of a tunnel and between cliffs stood half inside the wall. Now they are in front of the tunnel, or behind it.

## 1.0.0-rc4 – 2026-12-29

See also the [release notes](doc/releases/1.0.0-rc4.md).

### Added

- **Track editor:** the button "New" starts an empty track.
- **Track editor:** all tiles are always there, sorted by groups. Before, only those of the loaded track could be seen. Point at one to see its name. A saved track only contains the tiles that it uses.

### Changed

- In the main menu, the road ends in a wide corner with red and white curbs, on every track. Before, it could stop at the horizon, for example on "downhill".

### Fixed

- The AppImage had no sound on systems with PipeWire that also have its JACK library.
- Below the horizon there was sky instead of land, for example on the track "downhill" and in jumps. Now it has the color of the ground of the track.
- Tunnels on flat land had holes: there was no ground beside them, they were invisible from outside, and the slopes of the entrance had no walls.
- The Jeep, the monster truck and the old Ford rolled over in fast corners. Now they stay on their wheels, and are faster on most tracks. Their old best times can be beaten more easily.
- The mouse pointer was small and hard to see, above all on large screens. Now it is white with a dark border, and grows with the window.

## 1.0.0-rc3 – 2026-12-28

See also the [release notes](doc/releases/1.0.0-rc3.md).

### Security

Version 1.0.0-rc2 and all older ones have these problems, so please update before playing over a network.

- A damaged or malicious track could crash the game with impossible numbers. Tracks can also come from a package, or from the server of a network game.
- A very large picture could write outside of its memory, and maybe run foreign code. Pictures can also come from the server of a network game.
- Somebody who asked a server for a file and then said nothing stopped all downloads from it, until it was started again.
- Who joined a server, chose cars and left again used up the places for players.
- Many messages at once could need very much memory.
- One computer could take all places for players on a server. Now it can have at most 16 cars.
- A small file could become a picture that needs more than 1 GB of memory for a moment. Now the size is checked before.

### Changed

- The track map during the race is 10% smaller. The road and the cars on it are as easy to see as before.
- Spelling mistakes are corrected in the French, Hungarian, Dutch and Portuguese translations, and a few in English and German. The same things always have the same name now.
- Pictures of cars, tiles and tracks have to be PNG, JPEG or SGI files. Others, for example BMP, did work before, but nothing in the game uses them.

### Fixed

- With the manual gearbox, a car that rolled back in the first gear, for example on a slope, had no power at all and couldn't drive on. The LEGO car had this problem with the automatic gearbox too. Versions since 0.9.0 are affected.
- The game ended when the name of a server was wrong. Now it shows a message.
- The game ended when it couldn't save the best times.
- A server could stop forever when a client asked for the players while a race was starting.

## 1.0.0-rc2 – 2026-12-26

See also the [release notes](doc/releases/1.0.0-rc2.md).

### Fixed

- The AppImage didn't start on Linux systems without the package `libopengl0`, for example on many computers with Ubuntu. Versions 0.8.0 to 1.0.0-rc1 are affected.

## 1.0.0-rc1 – 2026-12-26

The first release candidate of version 1.0.0. See also the [release notes](doc/releases/1.0.0-rc1.md).

### Security

- A manipulated picture could write outside of its memory, and maybe run foreign code. Pictures can also come from the server of a network game, so please update before playing over a network. Version 0.9.0 and all older ones are affected.
- Damaged replays and models could use very much time or memory.
- One computer can take at most 12 of the 32 places on a server, and who only joins and then says nothing loses the place after some seconds, if others need it.
- A download that is interrupted while it is saved doesn't leave a part of the file.

### Added

- Graphics style "Retro", in the graphics settings: large pixels, plain colors, and no shadows or reflections. The instruments and menus stay sharp. The size of the pixels can be chosen; "Large" has 200 lines, as the original. It is also much faster on slow computers. (#8)
- Graphics quality in one setting: low, medium, high or maximum. Single settings can still be changed. (#9)
- **Power gear**, the famous bug of the original, in the game settings: with enough speed in the highest gear, a hill or a jump makes the car much faster, and grass doesn't slow it down. It has its own best times and ghosts. Off by default, and not in network games.
- Track editor: new tiles turn to the direction of the road by themselves. R still turns them by hand, and A switches this off.
- **Original dashboards:** cars imported from the original Stunts bring their own dashboard for the view out of the car, with the steering wheel, the needles or digits, and the gear lever that shows up when shifting. Import cars again that you already have.
- **Real mirrors:** the mirrors in these dashboards show what is behind you, and not a painted road any more. The time, the map and the co-driver make room for them. They can be switched off in the graphics settings.
- **Car packs:** import one or many cars with one `.zip` file, cars of the original Stunts as well as cars made for this game. The `.zip` files of single cars can also be together in another one. Drop the file onto the window in the main menu, the car selection or the track selection; everything that is in it gets imported.
- The game remembers the players with their names, cars and colors, and the last track. At the first start, it asks for your name, for the best times.
- **More parts of the original tracks:** ramps of bridges, with pillars or solid, wide corners with a split, cactuses and gas stations. Before, the import replaced them with similar ones, or left them out. They are in the track editor too. Import tracks again that you already have.
- **Retro sounds:** engine, tires and crashes like on an old sound card. They belong to the graphics style "Retro", or can be chosen in the sound settings.
- A crash sounds like what was hit: stone, metal, wood or grass, also in replays and network games.
- A new song. The music doesn't always start with the same one any more.
- **Track packs:** a `.zip` file can have thousands of tracks of the original Stunts. The game shows the progress, asks only once about tracks that already exist, and keeps different tracks with the same name.
- **Track list with groups:** all tracks, favorites, those of the game, your own ones, and one group for every imported track pack. Tab or a click on the arrows changes the group, the space bar or a click on the star makes a track a favorite, and F5 or the die picks any track of the group. On a gamepad, these are LT and RT, X, and Y. For packs that you already have, import the file again, and answer "No" to keep the tracks and times; then the group shows up.
- **Best times of the original Stunts:** if there is a `.hig` file next to an imported track, also in a track pack, the track selection shows the best time from back then, with the driver and the car. They are only for comparison, because the cars drive differently here. For tracks that you already have, import the file again and answer "No", or import the `.hig` file alone.
- **Easier steering with the keyboard:** at high speeds, a key only steers as much as the corner needs, and not always as much as possible. When it is held longer, and with the handbrake, it is the full steering. It is on by default, and can be switched off in the game settings.
- **New track map:** it is at the left side now, or at the right side if you like that more. The background is gray and a bit transparent, the road is thicker and has round corners, and your car is an arrow that shows the direction.
- **FreeBSD:** a package for FreeBSD 15, which is built and tested like the ones for the other systems.
- Turn back time: hold B (on a gamepad: D-pad down) in a quick race with one player, and the race runs
  backwards for up to 20 seconds. All cars and the clock go on from there. A race in which you have done
  this gives no best time, medal or ghost.
- A signpost: after a spin, next to the road or in the wrong direction, an arrow and marks on the road
  show where the race goes on. It can be switched off in the settings.
- Typing the beginning of a name, or of a word in it, finds a track or a car in the list.
- **Medals:** gold, silver and bronze for good times in a quick race. A computer player sets the times on every track, with the same car as yours; so a jeep can win gold too. They are shown after the race, while loading, and in the list of the tracks. No medals for races for stunt points, or if the computer player doesn't reach the finish.
- **Car radio:** when another song starts, a radio like in the nineties shows its title for some seconds. It can be switched off in the sound settings. For your own music in the folder `music`, it uses the title and artist in the `.ogg` files.
- **Music of other programs** (Windows 10 and newer, Linux and FreeBSD): with "Music from: Other programs" in the sound settings, the car radio shows what Spotify, a browser or another player is playing, the key for the next song works there too, and the music of the game is silent meanwhile.
- **Holidays:** some decoration at Christmas, New Year, Easter, April 1 and Halloween, in the menu and next to the road. At Easter, a golden egg is hidden on every track. On April 1, beware of the colorful border in a quick race: as long as it is there, gas and brake have changed places. Otherwise, it changes nothing about the driving. The setting "Holidays" switches it off, or on for every day.
- Packages: share tracks as `.zip` files together with their own tiles, and add new tiles to the game. See [doc/packages.md](doc/packages.md).

### Fixed

- Imported cars of the original Stunts: cars with hidden rear wheels were rejected, and motorcycles and
  cars with three wheels fell over.
- If a car pack also contained older versions of a car, one of these could be imported.
- The page after a race didn't react to the keyboard or a gamepad, only to the mouse.
- Replays immediately jumped to their end instead of playing.
- The game ended on some tracks with crossing side roads, when a car took a wrong way.
- Music with another sample rate than 44.1 kHz had the wrong speed, and mono files were twice as fast.
- The game ended if there was no music, or a damaged music file.
- The horn had a key, but no sound.
- On some tracks with many trees or roads, a giant palm or road was around the track in the track selection, and on the ground in the style "Retro".
- **The speed of the game depended on the frame rate:** the clock of the race was right, but the cars were too slow with most frame rates, for example about 40 % at 144 Hz, and too fast above 240 frames per second. Best times and ghosts from before can be slower or faster than what is possible now. If the game feels too fast, change "Game speed" in the settings.
- **Computer players** know loopings, spirals, short divided roads and the height of ramps on imported tracks now. They reach the finish on about three of four tracks of the original Stunts, with fast cars on nine of ten; before, it was about half of them. Tracks don't have to be imported again.
- Computer players land behind a hill before the road goes up again, and not on the roof of a tunnel.
- A car that was exactly in the middle of the road could fall through it.
- A car below the ramp of a bridge could be pressed through the ground. The ramps are closed there now.
- Some tracks of the original Stunts could not be imported, because the finish is only on a side road of a split.
- Only the first 2000 files of a `.zip` file were read.
- The picture of the car was dark when configuring a player.
- If the graphics card can't do 8x anti-aliasing, the game now uses 4x or 2x instead of none.
- Reflections on the cars need less computing time with a large viewing distance.
- The style "Retro" had some fog in clear weather.
- A damaged picture of a track or a car could end the game.

## 0.9.0 – 2026-12-25

See also the [release notes](doc/releases/0.9.0.md).

### Security

Version 0.8.0 and probably all older ones have these problems, so please update before playing over a network.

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

## The original project

By CJP and others, first on their own website and on [SourceForge](https://sourceforge.net/projects/ultimatestunts/).
Put together from the [planning page](https://ultimatestunts.nl/index.php?page=5&lang=en) of the
[old website](https://ultimatestunts.nl/), in short words. Versions without a date have none there either.

### 0.7.8 – January 2017

The last state of the source code (SVN r300), and the base of this repository. There is no known list of its changes.

### 0.7.7 – 2012-09-07

- Many new cars by Guido Consogno, and a new picture behind the menu
- Installation on Windows Vista and 7

### 0.7.6 – 2011-02-03

- Collisions between cars are more accurate
- Track editor: environment, and changing the size of a track
- Pause, easier setting of keys, better joysticks
- Music as Ogg files with libvorbisfile; OpenAL on Windows, too

### 0.7.5 – 2008-06-23

- Cars are a bit easier to drive, and the settings easier to understand
- The track editor finds the route by itself
- Tracks can use the `.conf` files of tiles directly

### 0.7.4 – 2008-01-29

- Wrecked cars smoke; crashes are also part of replays and network games
- More settings for the environment, and a better sky
- Track editor: changing the collection of tiles
- Better support of Mac OS X

### 0.7.3 – 2007-10-16

- Cars can be wrecked
- Better sounds of collisions, a new mouse cursor, and finer settings for steering
- Compass in the track editor

### 0.7.2 – 2007-08-08

- The track editor is a part of the game, and easier to use
- Online games with a list of servers
- Subaru Impreza, better tiles, and models from Blender as `.obj`

### 0.7.1 – 2007-05-22

- Map of the track during the race
- Pictures of the horizon, and a window for choosing files
- Repairs for the sound with OpenAL

### 0.7.0 – 2007-01-23

- First functions for changing tracks in the track editor
- Settings can be changed in the game
- Light that depends on the place, like in tunnels, and tiles that move
- Ferrari F40

### 0.6.3 – 2006-10-13

- Choice of the car color, with a preview
- Waves on water, lens flares, and JPEG textures
- A first simple computer player

### 0.6.2 – 2006-08-25

- Beginning of the track editor, with the import of old Stunts tracks
- Dashboards and shadows of the cars
- Porsche 911, new tiles and tracks
- Windows: the language is chosen automatically

### 0.6.1 – 2006-01-12

- Replays
- Search for servers in the local network, and smoother network games
- Jeep, and a page with credits

### 0.6.0 – 2005-12-02

- Network games download missing files, and exchange rules and best times
- A camera closer behind the car, and exact times at the finish
- New default track, and LWO models

### 0.5.6 – 2005-09-14

- Best times are shown and saved
- `make install` works, and files of the user have their own folder

### 0.5.5 – 2005-05-26

- Time penalties, sounds of collisions, light at night, more tiles

### 0.5.4 – 2005-03-31

- Own physics engine instead of ODE

### 0.5.3 – 2005-02-25

- Faster graphics with vertex arrays, the `.glb` format for models, and menus in several languages

### 0.5.2 – 2005-01-28

- First network games in the new structure, typing of texts, downforce, a new car and a new track

### 0.5.1 – 2004-12-23

- Better looking menus, textures on cars, and an easier installation

### 0.5.0 – 2004-11-18

- New user interface with text menus, and 3DS models

### 0.4.x: collisions and physics

- **0.4.7** – 2004-10-13: new renderer with real reflections, split screen, OpenAL
- **0.4.6** – 2004-09-15: automatic gearbox, several cars, grip depends on the ground, transparency
- **0.4.5** – 2004-08-23: loopings, sound of sliding tires, a larger track
- **0.4.4** – 2004-06-14: complete simulation of a car
- **0.4.3** – 2004-06-02: physics with ODE, beginning of the car simulation
- **0.4.2** – 2004-03-12: cars rotate, and react better to collisions
- **0.4.1** – 2003-12-03: collisions with the faces of the models
- **0.4.0** – 2003-10-21: first simple collisions

### 0.3.x: a new beginning

- **0.3.4** – 2003-09-19: wheels are separate from the car, lists of music
- **0.3.3** – 2003-07-08: choice of the track, tiles that are larger than one square
- **0.3.2** – 2003-04-23: new tiles and cameras, and the tile editor is back
- **0.3.1** – 2003-03-12: sound and joysticks are back, with sound in 3D
- **0.3.0** – 2003-02-10: written again with SDL, playable without a server; without network and sound at first

### 0.2.x: cars and sound

- **0.2.4** – 2003-01-21: other sizes of tiles and cars
- **0.2.3** – 2002-11-20: sound with FMOD, and an opponent for tests
- **0.2.2** – 2002-11-07: view to the back, joysticks on Linux
- **0.2.1** – 2002-11-01: better cars and places at the start, a picture around the world
- **0.2.0** – 2002-10-09: first real cars

### 0.1.x: client and server

- **0.1.7** – 2002-10-01: choice of the port, more commands for the server
- **0.1.6** – 2002-09-17: joysticks, and a change of the resolution on some systems
- **0.1.5** – 2002-09-04: games with several players work
- **0.1.4** – 2002-07-23: fog
- **0.1.3**: repair of a memory error
- **0.1.2** – 2002-07-10: better light, and repairs
- **0.1.1** – 2002-07-04: client and server work together
- **0.1.0**: tile editor, first network code, water and coasts

### 0.0.x: the first steps

- **0.0.9**: picture in the background
- **0.0.8**: triangle strips
- **0.0.7** – 2002-06-03: drawing while nothing else happens
- **0.0.6** – 2002-06-03: file with settings
- **0.0.5** – 2002-05-30: smaller textures far away
- **0.0.4** – 2002-05-24: whole tracks from a file

Before that, until June 2001, there were three attempts: with SVGAlib, with Qt, and with GLUT.
