# Track editor

Start it in the game, at the sign "Track", or as the program `ustuntstrackedit`. From the game, you
can also drive on the track right away.

## The window

- **Top:** load, import, save, exit, undo, redo, tiles, scenery, size, and "Test drive" if the editor
  was started from the game.
- **Left:** the tiles, and the buttons for placing, turning and removing them. The compass is below.
- **Middle:** the track. The blinking tile is what you get if you place it now.
- **Below the bar:** the name of the track, the route and the position. "The route is not complete" means
  that the road doesn't lead from the start to the finish yet.

## Keys

| Key | Mouse | Gamepad | |
|---|---|---|---|
| arrows | click | D-pad, left stick | move the cursor |
| page up, page down | | LB, RB | higher, lower |
| enter | click again | A | place the tile instead of the old one |
| insert | | | add the tile to the old one |
| delete | | left stick button | remove the tile |
| tab, shift + tab | | Y | next, previous tile |
| R | | X | turn the tile |
| A | | | turn new tiles automatically, so that they fit to the road |
| Q, E | drag | right stick | turn the view |
| +, - | wheel | LT, RT | zoom |
| ctrl + Z, ctrl + shift + Z | | back | undo, redo |
| T | | start | test drive |
| esc | | B | exit |

## Tiles

A track has its own list of tiles. "Tiles" changes it: add tiles of the game, import a package with new
ones, remove tiles that are not used, or save the track together with its tiles as a package
(see [Packages](packages.md)). A track without unused tiles loads faster.

## Scenery and size

"Scenery" changes the clouds, the background, the colors, the direction of the light, and the season. In winter, there is
snow instead of grass, also on hills, next to the roads and on the pine trees. Every track can be a winter track, and drives as before. The player can
still choose another time of day and weather for a race.

"Size" asks for every side how many rows are added. A negative number removes rows.

## Tracks of the original Stunts

"Import" makes a track from a `.trk` file. For many files or a `.zip` file, use the track selection of the
game instead. Which tiles are used is in `data/misc/trackedit.conf`; the format is described in
[File formats](file-formats.md#tracks-of-the-original-stunts-trk).

Your tracks are in the folder `saveddata/tracks` of your saved data.
