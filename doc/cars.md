# Cars

A car is a `.conf` file in `cars/`, with a model of its body and one or two models of wheels. The easiest
way to make one is a copy of a car that is similar. How to share it is in [Packages](packages.md), and
how to make the models in [3D models](models.md).

To try it, put the files into `saveddata/cars/` of your saved data (`~/.ultimatestunts`, on Windows
`%APPDATA%\.ultimatestunts`), or make a `.zip` file and import it.

All values are in SI units: meters, kilograms, seconds, newton meters, watts and radians. x is right, y
is up, and the front of the car is at negative z.

| From | To | Factor |
|---|---|---|
| km/h | m/s | 0.278 |
| hp (metric) | W | 735.5 |
| rpm | rad/s | 0.105 |

## The file

Good examples are `data/cars/ferrarif40.conf`, which explains every value, and `blitzgt.conf`, an electric car.

### [description]

`fullname` is the name that the player sees.

### [body]

| Value | |
|---|---|
| `geometry` | the model, `cars/mycar/body.glb` |
| `mass` | kg |
| `size` | width, height, length: how hard it is to turn the car. Larger = slower reactions |
| `centerofmass` | relative to the origin of the model. Lower = the car leans less |
| `camerapos` | the eyes of the driver |
| `cwa` | air resistance: force = `cwa` * v² |
| `rotationdamping` | slows down spins |

### [frontwheels] and [rearwheels]

| Value | |
|---|---|
| `geometry` | the model of the left wheel. Its collision planes give the radius |
| `position` | of the right wheel; the left one is mirrored |
| `visible_x` | optional: draw the wheel at another x |
| `mass` | kg |
| `mu` | grip |
| `roll` | rolling resistance |
| `suspk`, `suspd` | spring and damper |
| `brakemax` | the maximum torque of the brake, Nm |
| `steermax` | the maximum steering angle, rad. 0 at the rear of most cars |
| `traction` | the part of the engine's torque: 0 and 1 for a car with rear wheel drive, 0.5 and 0.5 for all wheels |
| `downforce` | force = `downforce` * v² |
| `tractionstiffness`, `cornerstiffness` | the tires, only for the handling "Classic" |

### [engine]

| Value | |
|---|---|
| `zerotorque` | Nm at 0 rad/s |
| `maxtorque`, `w_maxtorque` | the maximum torque, and its engine speed |
| `maxpower`, `w_maxpower` | the maximum power, and its engine speed |
| `w_zero` | the engine speed at which there is no torque any more |
| `torquecurve`, `torquestep` | optional, instead of the curve from the values above: the torque at 0, 1, 2 ... times `torquestep` rad/s |
| `launchtorque`, `w_launch` | optional: the torque in the first gear below this engine speed |
| `gear0` | reverse, a negative number |
| `gear1` ... `gear6` | leave gears out with 0 |
| `differentialratio` | is multiplied with every gear |

### [sound]

`engine` is a `.wav` file that is repeated, and `enginerps` the engine speed (rad/s) at which it was
recorded. With `electric = true`, the car makes no sound when it stands still.

### [skin]

`texture` is the only picture that the models can use, and `defaultcolor` the paint.

### [lights]

`front_pos` is the right headlight. The rear lights are either parts of the model, with their names in
`rear`, or lamps at `rear_pos` with the radius `rear_radius`.

### [dashboard]

Gauges have a picture (`analog_vel_tex`), a position and radius relative to the screen, the angles of the
needle for zero and for the maximum (`_an0`, `_an1`), and the maximum (`_max`, in m/s or rad/s).
`digital_vel_*` and `digital_rpm_*` are numbers instead. `cockpit` is a dashboard of the original Stunts.

`wide_cockpit` is a cockpit for narrow and wide windows, such as `cars/f1/cockpit`. The gauges are still needed for
the other view inside the car. It consists of pictures, which `tools/makecockpits.py` explains and draws, and of a
file, `cars/f1/cockpit.conf`, that tells where the moving parts are. All sizes there are fractions of the width of a
window with 4:3, from the middle and from the lower edge. Leave out what the car doesn't have:

| Section | |
|---|---|
| `[speed]`, `[engine]`, `[boost]` | needles: `pos`, `length`, `color`, the angles for zero and for the maximum (`an0`, `an1`), and `max` as on the scale: km/h, rpm, or 1.0 for the boost |
| `[throttle]` | a lever that follows the gas, with the same values as a needle |
| `[wheel]` | `pos`, `radius`, and `angle`, how far it turns. Without a picture of a wheel, there is only a mark on it |
| `[numbers]` | digital ones: the places `speed` and `gear` from the middle, `y`, `size`, and the `color` of the speed. It has three digits, or as many as `digits` tells. With `unit = true`, "km/h" is below it |
| `[letters]` | R and D of an automatic gearbox: their places `reverse` and `forward` from the middle, `y`, `size`, and the `color` of the one that is on |
| `[power]` | a row of bars that follows the gas: how many (`count`), `pos` of the first one, `step` to the next one, `width`, `heights` of the first and of the last one, and `color`. The picture shows all of them dark |
| `[gate]` | the gate of the gears: `pos` of its middle, `step` to the next column and row, and the size of the `knob`. It slides into the screen when the gear changes, if it has its own picture, `_gate.png`; otherwise it is always visible |
| `[display]` | a screen for messages, split times and songs: `pos` of its middle, `size`, and `color`. The picture shows it empty. Without it, they are in a line below the clock |
| `[meter]` | `pos` and `size` of the picture of a meter in the middle |

### [controls]

`steerspeed_out` and `steerspeed_in` tell how fast the wheels turn away from the middle and back, for
the handling "Classic".

## Tuning

Start with the values of a real car. The game shows top speed and acceleration in the car selection,
calculated with its physics.

**Top speed:** the engine is as strong as the air: `v = (maxpower / cwa)^(1/3)`. The last gear should
reach the maximum power there: `gear * differentialratio = w_maxpower * radius / v`.

**Acceleration:** in the first gear, the wheels should be close to spinning. The force of the engine is
`gear1 * differentialratio * maxtorque / radius`, and the tires can use about
`mu * mass * 9.81 * (part of the weight on the driven wheels)`.

**Brakes:** more than `radius * mu * (weight on the wheel)` is useless. The front wheels need more,
because the car leans forward.

**Corners:** the fastest speed in a corner is about `sqrt(mu * 9.81 * R)`, plus the downforce.

| The car ... | Try |
|---|---|
| slides straight on (understeer) | more `mu` or `downforce` at the front, less at the rear, or a center of mass that is further back |
| spins (oversteer) | the opposite |
| reacts too slowly | smaller `size` |
| is nervous | larger `size`, more `rotationdamping` |
| lifts its nose in jumps | more `downforce` at the front |
| rolls over | a lower center of mass |

Try all four driving models ("Settings - Game"), because they use the values differently
(see `simulation/handling.h`). The test `performance` prints the data of all cars:

```bash
ctest --test-dir build -R '^performance$' -V
```
