# Meridian Spires • Skylark01

See [native integration, dependencies and developer log](NATIVE.md) for the approved existing car sources, the guard around the pilot export, the rotor-only authoring tool and the native acceptance gates.

**Isolated FS05 gameplay source.** Meant for the current private Four Shores host after review and native testing by Dot. Existing launches and saves stay unchanged. No release approval.

The player can board a parked Skylark, drive along supported ground, rise above the street, choose their own direction, cross to a marked roof and get out where there is room. The flight controls use the same pawn and save anchor throughout the trip. Aircraft on scenic routes and paid taxis keep their existing roles.

## What this source reuses

The movement, lift reserve, steering, charge, swept hull and tyre contacts adapt `EBMMeridianCar` from [#101](https://github.com/liamjfx-source/elastic-band-man-2/pull/101). The earlier actor depends on a different world and hero. `Source/Skylark/SkylarkFlight.cpp` exposes those rules to the FS05 host through its actual world probes. The rotor poses and yoke values follow the original car and [SkyPilot #170](https://github.com/liamjfx-source/elastic-band-man-2/pull/170). `MANIFEST.json` pins those source dependencies and lists the private inputs to obtain from Dot. Do not transplant the old city, services, pawn or saved progress.

For younger players, a short press rises 3.5 m into a hover. Holding Rise continues up. Lower over a marked pad also brakes the car. Touchdown requires the centre, all four wheel contacts and all four outer contacts to agree on one pad. If the centre overlaps the pad but a corner is outside, move towards the middle. The driver needs space at one door and a supported walkable landing for the full capsule. A blocked exit keeps control in the seat. A depleted car can still reverse, manoeuvre, land and recharge.

## Controls

Follow the **Flying car** arrow on foot. It points to a parked car on your level. Walk close enough to get an entry prompt. After take-off, aim towards the gold ring and climb higher than the landing deck. When asked, **hold forward and Lower together**. The car slows while you line up. Keep holding until the fans fold. If you missed the turn, let go, point back towards the ring and try again. To make your own approach, turn or let go at any time.

| Action | Keyboard and mouse | Xbox | Touch |
| --- | --- | --- | --- |
| Get in | E or F | Y | Get in |
| Drive and turn | WASD | Left stick | Go, Back, Left, Right |
| Take off or climb | Space | RB | Rise |
| Descend and land | Left Ctrl | LB | Lower |
| Slow down on approach | W + Left Ctrl | Forward + LB | Go + Lower |
| Stop | Left Shift | A | Brake |
| Look around | Left drag | Right stick | Drag clear space |
| Centre camera | Home | Right stick click | Release to centre |
| Zoom | Scroll wheel | Automatic | Automatic |
| Get out on the ground | E or F | Y or B | Get out |

Release the controls after boarding, resuming or changing orientation. Moving a finger across a button cannot trigger a different action. Two fingers can climb and drive together. The camera returns behind the car when released. The host reads the same layout that draws each button.

## Portable verification

Run from `Tools/FS05Skylark` in a C++20 shell. Set `OUT` to a writable scratch directory outside any game.

~~~sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wshadow \
  -ISource/Skylark Source/Skylark/SkylarkFlight.cpp Source/Skylark/SkylarkControls.cpp \
  Source/Skylark/SkylarkSite.cpp Source/Skylark/SkylarkCorridor.cpp Tests/FlightChecks.cpp -o "$OUT/flight"
"$OUT/flight"
~~~

The fixture tests the actual flight code against synthetic geometry. It checks two-way travel at street and roof heights at eight frame rates, occupied and blocked doors, unsupported edges, obstacles, control release, charge reserve and interruption. It supplies no coordinates for FS05 and cannot establish native behaviour, input feel, actual boarding, rendering or performance.

## Integration boundary

Target `/Game/Quays/Maps/FS05` on the current independently verified SaveNative parent. The public #217 FS01 checkpoint and older H01 taxi clearance are unsuitable as site data. Retain the ordinary and developer profile separation, grounded save semantics, map, controls outside the vehicle, airport, ferry, existing traffic, rides and private art. Native validation requires two real pads at different heights, both directions in compact and full modes, a second car, occupancy and blocked pad tests, camera and seated-pose evidence, clean exit and grounded cold recovery from a disposable airborne session. Repeat keyboard, Xbox and touch checks on the actual devices. No personal profile or live edits.

Revert by omitting this folder and all optional hooks from the disposable candidate. Keep every previous binary, profile, asset and launcher intact.
