# File formats

All text files are UTF-8, with lines that end like on Unix or Windows. File names are relative to the data
folder, with `/`. The game looks for a file in the folder of the player first (`savedir`), and then in its own
(`datadir`).

`.conf` files have sections (`[name]`), values (`name = value`) and comments (`#`). The one of the game,
`ultimatestunts.conf`, explains its own values. Cars are described in [Cars](cars.md).

## Tracks (.track)

Text files. After the header, there are sections between `BEGIN` and `END`, always in this order. Everything
between two sections is a comment; there are no comments inside of them. A small example is
`data/tracks/small.track`.

**1. Header:** four lines: `TRACKFILE`, the number of tiles from west to east (x), from north to south (z), and
the number of layers.

**2. Textures:** normally empty, because the tiles know their textures.

**3. Scenery:** `name = value`. Colors are red, green and blue from 0 to 1.

| Name | |
|---|---|
| `sky`, `horizon`, `envmap` | pictures of the clouds, the background and the reflections |
| `lightdir` | where the light goes to, length 1 |
| `lightcol`, `ambientcol` | light, and light in the shadow |
| `skycol`, `horizonskycol` | the sky above, and at the horizon |
| `fogcol` | fog |
| `envcol` | color of the pictures of the clouds and the background |
| `season` | `winter` for snow; summer if it isn't there. It only changes the look, and best times stay valid. |

**4. Tiles:** one `.conf` file per line. The first one has to be `tiles/empty.conf`.

**5. Grids:** one section for every layer. Every line goes from west to east, and the lines from north to south.
Every tile begins with a tab, and is `tile/rotation/height`:

- `tile`: its number in the list above, from 0
- `rotation`: 0 to 3, in steps of 90° counter-clockwise, seen from above
- `height`: the level, 18 m each. The layers have nothing to do with it: they only allow several tiles at one
  place, such as a bridge over a road.

**6. Routes:** the ways that lead to the finish. Every line is `x,z,layer:`, and the last one of a route has
`end` after the colon. Older files have times there; they are ignored.

- The first route begins at a tile with the start, and ends at one with the finish.
- Every other route begins at a tile of an earlier route, and ends at one, or at a finish.

The track editor writes them itself. The game refuses a track with a wrong route.

## Tiles (.conf)

They are described in [Packages](packages.md#a-tile). Additional values in `[model]`:

- `flags`: `s` for a start, `f` for a finish
- `textures`: every texture can have `mu` (grip), `roll` (rolling resistance), `drag` (how much it slows down
  every car, see [Packages](packages.md#a-tile)) and `scale` (2, 4 ...: a smaller
  picture is enough)

`roll` also tells what the ground is: more than 10.5 is grass, more than 4.5 is dirt, and less than 0.6 together
with `mu` below 0.75 is ice. The sound of a collision depends on words in the file name of the picture, such as
`wood`, `metal` or `sand` (`simulation/material.cpp`).

## Models (.glb)

Not the format of glTF! Binary, and all numbers are big-endian. `u32` is an unsigned number with 4 bytes, and `u8`
one with 1 byte. `fixed(s)` is a `u32` for a number with a sign: `value = (u32 - 0x7FFFFFFF) * s`.

The file begins with the 4 bytes `\0GLB`. Objects follow until the end:

| | |
|---|---|
| `u32` | type: 1, or 0 for the older format |
| `u32` | length of the name, a multiple of 4 |
| | name, filled up with zeros |
| `u32` | length of the data |
| | data |

The data of an object:

| | |
|---|---|
| `u32` | length of the animation data (28 without pictures) |
| `u32` | length of the material |
| `u32` | number of vertices |
| `u32` | number of indices |
| | animation, material, vertices, indices |

**Animation:** `u32` flags (1 = rotation, 2 = pictures), the center of the rotation as 3 x `fixed(0.001)`, and its
speed as 3 x `fixed(1000 / 128 / 65536)`: the vector is the axis, and its length rad/s. With the flag 2: `u32` time per
picture in ms, `u32` number of pictures, and their names like in the material.

**Material:**

| | |
|---|---|
| 4 x `u8` | color, opacity. The opacity 0 with 255 for blue means: the paint of the car |
| 4 x `u8` | color that replaces the texture if that is very small or switched off |
| `u8` | layers: 1, 2, 4, 8 for `1` to `4`, 16 for `c`, 32 for `s` |
| `u8` | reflection |
| `u8` | own light |
| `u8` | 0 |
| | number of the texture as text, or nothing; ends with a zero, and is filled up to a multiple of 4 |

**Vertex:** position as 3 x `fixed(0.001)`, normal as 3 x `fixed(1 / 128 / 65536)`, and texture coordinates as
2 x `fixed(1 / 65536)`.

**Indices:** `u32`, three for every triangle.

**Type 0:** many tiles still have it. There is no animation, and not the number for its length either. In the
material, 5 bytes that are ignored follow after the own light, so the number of the texture begins at byte 16 instead of 12.

`doc/examples/tilepack/make.py` is a short script that writes such a file.

## Replays (.repl)

A replay has the positions of the cars, and not the keys of the players. So it still works when the physics
change.

1. Text lines: the version (`MAGICHEADER` in `simulation/replayer.cpp`), the track, and the number of cars
2. For every car: a line with a length, and that many bytes with the car, player and settings
   (`CObjectChoice::getData`). The first car also has the weather, and `stunt_race`.
3. Up to 100 times per second: a line with the time, and the state of every car as in network games
   (`CCar::getData`), with its length before it

New values are added at the end, where older versions ignore them.

## Tracks of the original Stunts (.trk)

1802 bytes for 30 x 30 squares:

| Bytes | |
|---|---|
| 0 - 899 | what is on the square |
| 900 | background: 0 = desert, 1 = tropical, 2 = alpine, 3 = city, 4 = country |
| 901 - 1800 | terrain, with the rows in the opposite order |
| 1801 | not used |

`data/misc/trackedit.conf` tells which tiles replace them. The values have the form
`x,z,layer:tile/rotation/height;`, relative to the square, with the numbers of the tiles in
`trackedit.template`; there can be several of them. The names are hexadecimal:

- `terrain_XX`: water, coast and hills
- `tile_XX`: what is on the square
- `terrain_XX_YY`: something (`YY`) on a slope (`XX`)

## Tracks of Stunts Online (.tr2)

`trackedit/tr2file.cpp` makes a track of the original from such a file. There is no official description; what is known
is in [issue 45](https://github.com/redPanther/ultimate_stunts/issues/45). Numbers are little endian, and all maps begin with
the southern row.

| Bytes | |
|---|---|
| 0 - 13 | `STR2`, version (2 bytes), width, height, unknown (2), size of the file (4) |
| 14 - 1813 | what is on the square, 2 bytes each. Up to `0xff` as in `.trk` |
| 1814 | background, as in `.trk` |
| 1815 - 2714 | terrain |
| 2715 - 3675 | heights of the 31 x 31 corners, in half levels |
| 3676 - | chunks: name (4 bytes), version (1), length (4), data |

This game can't do everything of it yet:

- Heights: there is only one level, from a height of 1 on. Land is flat where a road can't go up or down.
- Objects beside the grid move to the middle of their square, if nothing is there. Turned, larger or colored ones look normal.
- Corners with 3 x 3 squares become normal ones with a straight road at both ends. Tiles that exist only there are replaced
  with similar ones.
- If more than half of the land is snow or ice, the track is in winter. Sand and asphalt beside the road become grass.
- Checkpoints, laps, and the choice of cars are left out.
