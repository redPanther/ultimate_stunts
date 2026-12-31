# Packages with tracks, cars and tiles

A package is a `.zip` file with tracks, cars, tiles that are not part of the game, or all of them.

## Using them

- **In the game:** in the track or car selection, choose "Import", or drop the file onto the
  window; that works in the main menu too. Tracks and cars are ready to drive, and tiles are
  installed together with them.
- **In the track editor:** choose "Tiles", then "Import a tile package (.zip)". The new tiles
  are at the end of the list on the left side.
- **Sharing a track:** in the track editor, choose "Tiles", then "Save this track with its tiles
  as a package". The file is saved in the folder `packages` of your saved data, on Linux and
  macOS `~/.ultimatestunts/packages`, on Windows `%APPDATA%\.ultimatestunts\packages`.

In network games, players without the tiles get them from the server.

The game checks everything before it installs a package. It never overwrites tiles, cars or tracks
without asking, and it only writes in `tiles/ID/`, `tracks/` and the folders of the cars.

Packs with cars or tracks of the original Stunts don't need any preparation: import their `.zip`
file as it is. It can also contain the `.zip` files of the single cars.

## Making cars

A car has a configuration file and a folder with the same name, as in the folder `cars` of the
game, for example:

```
cars/mycar.conf
cars/mycar/body.glb
cars/mycar/wheel.glb
```

Zip as many of them as you like. The easiest way to start is a copy of a car of the game, with
another name; change the paths in the `.conf` file too, such as `cars/mycar/body.glb`.

- The name (`mycar`) has only lower case letters, numbers, `-` and `_`. Choose one that no car of
  the game has.
- The files are either in the folder of the car, or files that the game already has, such as
  `cars/generic/engine2.wav`. Models are `.glb` files of this game, pictures `.png` or `.jpg`, and
  sounds `.wav` or `.ogg`. Only files that the `.conf` file uses are installed.
- An electric car has `electric = true` in the section `[sound]`, and no `engine` there: it gets the
  sound of an electric motor. With `enginerps`, the speed of the engine in rad/s (normally 1100), the
  sound becomes higher or lower.
- What the player sees is `fullname` in the section `[description]`.

## Making tiles

There is an example in [`doc/examples/tilepack`](examples/tilepack): a road over a hump. Zip the
files `pack.conf`, `hump.conf`, `hump.glb` and `stripes.png`, and import the result.

All files of a pack are in one folder; it doesn't matter where that is in the `.zip` file. Only
these files are allowed: `.conf`, `.glb`, `.png`, `.jpg` and `.txt`. The names have letters
without accents, numbers, `-`, `_` and `.`.

### pack.conf

```
[pack]
format = 1
id = example
name = Example tiles
author = Ultimate Stunts
```

| Field | |
|---|---|
| `format` | Always 1 |
| `id` | The name of the folder: lower case letters, numbers, `-` and `_`. Choose one that nobody else uses, for example with your name. |
| `name` | What the players see |
| `author` | Optional |

### A tile

Every other `.conf` file is a tile:

```
[description]
text = Hump

[model]
glbfile = tiles/example/hump.glb
textures = textures/grass2.jpg mu=0.9 roll=20;textures/road1.jpg mu=1 roll=1;tiles/example/stripes.png

[routes]
number = 1

[route0]
in_number = 1
in_0 = 0,0,-1
out_number = 1
out_0 = 0,0,1
```

- `glbfile` is the model, with the folder `tiles/` and the `id` of the pack. These are the `.glb`
  files of this game, not those of glTF. The program `ustunts3dedit` can make them from `.obj`,
  `.3ds` and `.lwo` files, and `make.py` in the example shows how to write one with a script.
- `textures` are the pictures of the model, in the order of their numbers there. They are either
  in the pack, or in the folder `textures/` of the game. `mu` is the grip (1 = road), `roll` the
  rolling resistance (1 = road, 20 = grass). `drag` is how much the ground slows down every car:
  the braking in g at 150 km/h, less when slower and more when faster. Without it, a road, dirt and ice
  have 0, and ground beside the road (`roll` above 10.5) has 0.03 x `roll`: 0.6 for grass, 1.2 for sand.
- `routes` tells where the road goes: the positions of the next tiles, relative to this one
  (x, height, z). The track editor needs it to find the way, and to turn new tiles. Tiles
  without a road, such as trees, don't have it.

A tile is 60 x 60 m large, from -30 to 30 m. Roads are 15 m wide, and one
level of the height is 18 m. A model can have at most 200,000 vertices, and a picture
4096 x 4096 pixels.

## If something is wrong

The game tells which file it doesn't like:

| Message | What to do |
|---|---|
| "... has no valid pack.conf" | Check `format` and `id`. |
| "... needs a newer version of the game" | The package has a newer `format`. |
| "The tile ... needs a missing file" | Check the names in the `.conf` file, also upper and lower case. |
| "The model ... doesn't fit its tile" | It uses more textures than the tile has, or is too large. |
| "The road of the tile ... is not valid" | Every route needs at least one `in` and one `out`, and they can't be `0,0,0`. |
| "The car ... needs a file that is missing or damaged" | Check the paths in its `.conf` file; its own files have to be in the folder with its name. |
| "The track ... needs a tile that is missing" | Save the track as a package again, with its tiles. |
