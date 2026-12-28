# 3D models

Models are `.glb` files. That is the own format of this game, **not** the `.glb` of glTF. Make a model with
any program, such as Blender, and convert it with `ustunts3dedit`, or write it with a script, like
`tools/makecars.py`, `tools/maketiles.py` and `doc/examples/tilepack/make.py`. The format is described in
[File formats](file-formats.md#models-glb).

## Rules

- The unit is meters. x is right, y is up, and the front of a car is at negative z.
- Triangles are visible from one side only: counter-clockwise, seen from there.
- Flat and round surfaces need the right normals, or the light is wrong.
- Transparent parts come last, because the parts are drawn in their order.
- The width and height of textures are powers of two. Textures that many models share are loaded only once.
- A tile is 60 x 60 m, from -30 to 30 m, and one level is 18 m high. Roads are 15 m wide.
- 5,000 to 12,000 triangles are enough for a car. Tiles are visible many times, so they need fewer.

## Layers

Every part of a model is in one or more layers ("LODs"):

| Layer | |
|---|---|
| `1`, `2`, `3`, `4` | visible: `1` when it is close, `4` when it is far away. A simple model uses `1234` for everything |
| `c` | cars and wheels: planes for collisions. Tiles: walls and other things to hit |
| `s` | tiles: ground to drive on |
| `c` and `s` | tiles: water |

The road of a tile is usually `1234s`, and a wall `1234c`.

## Cars

- One model is the body without wheels, and another one the left wheel with its axis at the origin. A
  second wheel model is only needed if the rear wheels are different.
- **Paint:** parts with the opacity 0 and the color 1,1,1 get the color that the player has chosen.
- **Collisions:** the body and the wheels need parts in the layer `c`, and those can't be the visible ones.
  Load `cars/generic/bodycollision.glb` or `wheelcollision.glb` as the additional layer `c`, and
  press `l`, which makes them fit. The planes of a wheel also give its radius.
- **Rear lights:** give these parts names, and write the names into the `.conf` file of the car.

## ustunts3dedit

The program shows the model in a window, and asks its questions in the terminal. So start it from a terminal,
and not in full screen mode. File names are relative to the data folder; the program saves in your own one,
`saveddata`. The textures that it shows are listed in `textures.dat`; the number before the list has to be right.

**A new model:** press `F`, answer `n`, choose the format (`.obj`, `.3ds`, `.lwo`, `.raw`, `.glt` or `.glb`),
and enter the file name. Turn, scale and move it (`r`, `s`, `t`), set the properties of its parts
(`p`, then `C`), and save it as `.glb` with `f`.

| Key | | Key | |
|---|---|---|---|
| arrows, page up/down | move the camera | `r` | rotate |
| end | look at the origin or the middle | `t` | move |
| `F`, `f` | load, save | `s` | scale to a size |
| `S` | choose the visible layers | `m` | mirror: turns the visible side around |
| `p`, `v` | select a part, a vertex | `a` | set coordinates that are almost equal to one value |
| `C` | texture, layers, color etc. of the part | `P` | split: keep one side of a plane |
| `n`, delete, `c` | new, delete, change a vertex or triangle | `o` | change the order of the parts |
| `d` | duplicate the part | `g` | calculate normals etc. |
| `l` | fit collision planes to the model | `R`, `T` | rotate, move the texture |
| `h` | help | esc | exit **without saving** |

To scale by a factor, use `r`, answer `n` to the three axes, and enter the new axes, for example `0.5,0,0`,
`0,0.5,0` and `0,0,0.5`.
