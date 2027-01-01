# Track editor

Start it in the game, at the sign "Track", or as the program `ustuntstrackedit`. From the game, you
can also drive on the track right away.

## The window

- **Top:** new, load, import, save, exit, undo, redo, tiles, scenery, size, the view, the grid, and "Test drive" if the editor
  was started from the game.
- **Left:** all tiles in groups, and the buttons for placing, turning and removing them. The compass is below.
- **Middle:** the track. The chosen tile follows the mouse and blinks: this is what you get with a click.
- **Below the track:** hints, or the name of the tile under the mouse.
- **Below the bar:** the name of the track, the route and the position. "The route is not complete" means
  that the road doesn't lead from the start to the finish yet.

## Keys

| Key | Mouse | Gamepad | |
|---|---|---|---|
| arrows | move the mouse | D-pad, left stick | move the cursor |
| page up, page down | | LB, RB | move the cursor higher, lower |
| shift + page up, shift + page down | "Raise", "Lower" | | raise, lower the land |
| enter | click | A | place the tile instead of the old one |
| insert | "Combine" | | add the tile to the old one |
| X, delete | "Delete" | left stick button | remove what is at the cursor; grass stays there |
| C | | | take the tile at the cursor, to place it somewhere else |
| 0 to 9 | | | common tiles; the numbers are in the list on the left |
| tab, shift + tab | | Y | next, previous tile |
| R | | X | turn the tile |
| A | | | turn new tiles automatically, so that they fit to the road |
| Q, E | drag | right stick | turn the view |
| | drag with the middle button | | move the view |
| V | "2D", "3D" | | view from above, or 3D view |
| G | "Grid" | | show or hide the lines between the tiles |
| +, - | wheel | LT, RT | zoom |
| ctrl + Z, ctrl + shift + Z | | back | undo, redo |
| T | | start | test drive |
| esc | "Place" | B | back to placing tiles; then exit |

In the view from above, north is at the top, and nothing is hidden behind hills. There the left mouse button and the right
stick also move the view, and Q and E turn it by a quarter. The first time, you see the whole track.

"Combine", "Delete", "Raise" and "Lower" are tools: choose one, and click at the places in the view. The tool stays active,
and has a yellow frame, until you choose a tile, "Place" or the same tool again.

After you have moved the view, it stays where it is, and only follows the cursor when that would leave the picture.

## Tiles

All tiles of the game and of your packages can be used in every track. The file of a track only contains the ones
that are used. With "Tiles", you can import a package with new ones, or save the track together with its tiles as a
package (see [Packages](packages.md)). There you can also replace a tile everywhere in the track: click on it, and
choose another model.

## A new track

"New" makes an empty track with a start, which is also the finish. Place the road from there, until it comes back
to the start.

## Hills, valleys and lakes

"Raise" and "Lower" change the land at the cursor by one level. The tiles around it become slopes, so there are no
holes. A slope becomes flat first.

- Straight roads go up and down with the land, but not to the side. Corners, stunts and buildings can't become slopes; they
  only move as a whole, when the place where they are is raised or lowered.
- For a lake, lower the land and place "Water" in the hollow. Then press "Lower" again: the water fills the hollow, up to
  the shores. If you lower the land beside it, the water flows there too. It can't get deeper. Raised land becomes an island.
- A road through a lake can stand on a narrow causeway: place "Causeway" on the water, and "End of a causeway" where it
  reaches the land. Then put the road on top of it with "Combine"; for this, the roads and stunts with the words "for a
  causeway" have no grass. They are at "Bridges and tunnels". The import of Stunts tracks makes causeways itself.

## Scenery and size

"Scenery" changes the clouds, the background, the colors, the direction of the light, and the season. In winter, there is
snow instead of grass, also on hills, next to the roads and on the pine trees. Every track can be a winter track, and drives as before. The player can
still choose another time of day and weather for a race.

For the clouds and the background, you see all pictures and choose one. Your own ones (`.png`, `.jpg`) appear there too when you
put them into the folder `environment` in the folder for saved data. If the name contains "clouds" or "horizon", they are only
in the list that fits. A background is four times as wide as high, with a transparent sky. A picture of clouds is square, with
a transparent sky too, and its sides should fit together.

You see the chosen clouds in clear weather. When it is cloudy, foggy or rainy, the clouds are gray, and the "Retro" graphics
always have the clouds of the original Stunts.

"Size" asks for every side how many rows are added. A negative number removes rows.

## Tracks of the original Stunts

"Import" makes a track from a `.trk` file, or from a `.tr2` file of [Stunts Online](https://stunts-online.com). For many files or a `.zip` file, use the track selection of the
game instead. Which tiles are used is in `data/misc/trackedit.conf`; the format is described in
[File formats](file-formats.md#tracks-of-the-original-stunts-trk).

Your tracks are in the folder `saveddata/tracks` of your saved data.
