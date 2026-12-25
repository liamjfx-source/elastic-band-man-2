# R48 infrastructure | V2-023A

## Scope

[RailInfrastructure.h](../../Source/ElasticBandManV2/AlpineRail/RailInfrastructure.h) generates static box placements for a separate passenger railway candidate. Its portable C++17 entry point is `EBMInfra::build(line, stops)`. The UE adapter can use `EBMRailData::buildStructures()` to resolve the embedded profile. Keep [source attribution](SOURCES.md) with every geographic derivative. See [the service notes](SERVICE.md) for motion and ticket logic.

The input follows the uphill direction in centimetres. Each row contains world X, Y, railhead Z, original ground Z and a structure flag. Each stop is an index of the train centre in those rows. Each returned box has an absolute centre, full length, width and height, then yaw, pitch and roll in degrees. For a centred 100 cm cube, use XYZ scale `(length, width, height) / 100` and `FRotator(pitch, yaw, roll)`. Use an identity parent or apply a consistent site transform to both train and route.

## Section and placement budget

| Assembly | Geometry and placement |
| --- | --- |
| Running rails | Centres at ±53 cm, 6 cm heads, 100 cm between gauge faces. Offset paths share mitred endpoints on curves. |
| Abt rack | Two 2.2 cm wide bars at ±2.8 cm, with crest lines 7 cm above the running surface. |
| Ties and ballast | 190 × 22 cm ties every 60 cm of 3D length. Carry the spacing across segment boundaries. The 226 cm bed extends into the graded surface. |
| Electrification | Two contact lines at ±42 cm, nominal contact height 480 cm. Plumb masts at 24 m intervals on the left. Bridge brackets move them clear of the body. In bores the hangers meet the soffit. |
| Surface and fill, flag 0 | Grade the track bed to railhead minus 58 cm. Use the original ground heights for deeper supports. |
| Bridge, flag 1 | Deck, edge parapets, stringers and piers at 14 m nominal spacing. High spans add deep steel lattice girders. Retain the lower of existing ground and the graded bed. |
| Tunnel and gallery, flag 2 | Five lining facets with thicker collars at both transitions. The host must clear overlying terrain from the vehicle corridor. |
| Cut, flag 3 | Extend retaining walls relative to original grade. Keep the platform side open near stops. |

Structure changes fall halfway between samples. The profile uses centimetre coordinates derived from the simulation fit. The piers, shelters, portal shapes and structural member sizes are visual estimates.

The 1,703-sample profile generated **33,887 placements** across 13 finishes, including 15,766 ties, six decks and six ramps. The 9,459.341 m route length includes clearance beyond both terminal stops. The regression budget is 39,000 boxes. Build once and batch by material and collision response. Avoid individual actors or per-frame regeneration. The moving train remains separate.

The long-route geometry omits individual rack teeth, ballast chips and clip hardware. [The Blender display fixture](../../Art/Alpine/polaris_track.py) models the close-up section with staggered teeth, 120 mm pitch, fastenings, ballast and optional contact wires. Keep it out of the full-route instance count.

## Station contact geometry

The station tangent runs between samples on either side of the stop. In horizontal station coordinates, +X points uphill and +Y is the right-hand side throughout the return journey. At a horizontal coordinate X the rail reference is `stop.z + X * tan(pitch)`, with pitch in radians for this formula.

* The 42 m concrete deck spans Y +165 to +680 cm. Its surface is 58 cm vertically above the rail reference at each X. The alert strip is outside the boarding lane.
* At X ±485 cm, Y +360 cm, the arrival point is on that same plane. Keep Y +260 to +470 clear for X −1400 to +1400 cm. The timber shelter, windbreak, benches and approach signs are behind the walking lane.
* Place sign text at horizontal X ±1690 cm, Y +600 cm, Z +263 cm above the rail reference. The backing is pitched to match.
* A 240 cm wide ramp at X +1230 cm connects Y +680 to +1880 cm. The 116 cm fall over 12 m gives 9.67% crossfall. The local roll is `atan((116 / 1200) * cos(pitch))`, which keeps both ends on the specified world-height planes even at a sloping station. Grade the landing to rail reference minus 58 cm through Y +2180 cm and X ±2100 cm. The original map needs substantial fill at Findelbach and a cut at Riffelalp.
* `EBMInfra::walkable(box)` selects the deck and ramp at each station. The host controls collision on other structures. Verify the two ramp transitions and actual capsule sweeps in the staged level. The ramp is a game access feature with no real-world accessibility certification.

## Reproduce portable checks

Run from the repository root with a C++17 compiler. Leave assertions enabled.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic Tests/Alpine/test_rail_infrastructure.cpp -o /tmp/rail-infra
/tmp/rail-infra
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DEBM_SURVEY Tests/Alpine/test_rail_infrastructure.cpp -o /tmp/rail-infra-check
/tmp/rail-infra-check
```

The first pass covers gauge, running-surface heights, curve joints, tie cadence, thresholds, boarding clearance, signs, ramp endpoints, structures and a 9.339 km synthetic plan. It checks a 180 cm clear lane between the ramp handrails. The second adds all six fitted stops and 75,150 oriented half-coach poses at 25 cm travel intervals. Each rigid half uses a conservative 1,688 × 265 cm rectangle from Z 37 to 369.5 cm in its own frame. It checks static scenery including wires, shelters, bridge structures and tunnel linings.

A further 996 positions check a plumb 100 × 100 × 200 cm passenger envelope from the lower ramp landings to both boarding points against the fixed scenery. These geometric sweeps exclude wheel contact, terrain, moving pedestrians and the engine's capsule solver.

For the independent foundation check, install NumPy and Pillow and keep the source height tiles available. Sample the centre, edges and corners of each pier against the original terrain before grading.

```sh
/tmp/rail-infra-check --piers | PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=Tools/Alpine python3 -c '
import sys
import landscape
from staging import ground
raw = landscape.verify()
samples = (map(float, row.split()) for row in sys.stdin)
depths = [ground(raw, x, y)-z for x, y, z in samples]
assert len(depths) == 153 and min(depths) > 0
print(len(depths), "footprint samples, minimum cover", round(min(depths), 1), "cm")'
```

All 153 footprint samples were embedded in the original terrain. The minimum measured cover was 79.1 cm. Recheck the final staged terrain and inspect the mountain-side views after any change to the profile, earthworks or pier layout.

## Native review and rollback

Use a separate staging level. Inspect the track at rider height, both portals of each bore, the gorge trusses and all six station approaches. Walk up and down both edges of every ramp and check the centre boarding lane in each direction. Confirm the six deck contacts and six landing contacts in the engine. Check draw calls, collision body count, memory and frame time on target hardware. The portable geometry evidence does not establish these results.

No existing level or terrain asset is changed by this header. Remove the isolated actor or return the test level to its pre-import copy to undo the generated geometry.

## Returning on foot from the landing

From the prepared ground at the bottom of each ramp, the ticket panel points to the ramp entrance, then up the slope and across the unobstructed part of the platform to A. Follow the directions on the full or compact panel. At the landing the player lines up outside the ends of the rails first. The timber handrails now block the player, while the small paint and edging remain decorative. Walking here cannot board the train or spend a ticket. Home remains available for recovery in the trial.

Use the [portable cache](PORTABLE.md) and run the following from the repository root.

```sh
python3 Tests/Alpine/run_portable.py "$cache" --case ramp --case infrastructure_survey --case platforms
```

The geometry check uses the final integer terrain faces, both rotated floor boxes and the same solid structure filter used by the actor. It checks a 38 cm radius, 90 cm half-height capsule with overlapping spheres. It samples the three walking lines every 2 cm and follows the actual direction cues from 123 starting points per stop in 10 cm steps. The six stops passed 202,218 support samples, 2,748 handrail probes and all 738 guided approaches. The largest measured terrain difference from the fitted landing plane was 3.117 cm. The minimum extra clearance to an obstacle along the sampled routes was 15.22 cm. This covers the marked approach on the trial terrain. Actual game movement, camera contact with the timber, close-up visibility and manual steering need an Unreal check.

### Native ramp verification

Use [the Ramps mode](../../Tools/Alpine/NativeTrial/START-HERE.md#ramp-and-terrain-test) in a separate candidate. Expected horizontal travel for each extra down-and-back walk is between 47.80 and 50.20 m. Refuse any sample without a supported player, with more than 9 cm of vertical error, an implausible movement step or the wrong ticket state. The controller tests include 216 simulated walks from 10 to 240 Hz with three walking speeds and variable frame intervals. Unreal must separately establish contact with a procedural mesh at the lower landing and an instanced static mesh at the platform. Check the real image of the 17 m direction cue first, then the two deck views at that station.

## R48 station entrances and shelter glazing

All six ramps have a two-sided sign. On the way in, the upper line names the station and the lower line uses the same train, door state and clock as the hanging platform display. When the train is waiting for somebody to step off, a right of way or a door to clear, the text follows that state. On the way out, look for **Ausgang / Exit**, the station name and elevation in the game. Both ends of the original platform now have names on their outer faces too.

The gate is level, even where the platform is steep. Each steel post has its own length. The sill is 2.72 m above the centre of the approach. There are 286 parts across the six entrances, including the front and rear information plates, white railcar and exit symbols, lamps, trim and four snow caps. The actor batches matching parts. Only the solid structure blocks the player. The windbreaks still block movement in both modes. In a fresh prepared POLARIS trial PBR or Snow uses the translucent glass material on all 20 shelter panes. Light or Original keeps the opaque windbreak. High-voltage insulators are separate. Glowing strips use an emissive material without additional dynamic lights.

```sh
python3 Tests/Alpine/run_portable.py "$cache" --case entrance --case ramp --case platforms
python3 Tests/Alpine/test_rail_deck_log.py --pwsh pwsh
```

The portable entrance check confirms 12 post bases embedded at all four corners, 274 contacts, 6,674 pair checks, both label faces, headroom, all 20 panes and the six displayed elevations. The ramp test includes the new structural boxes in all 738 guided approaches. The 52 synthetic parser checks cover changed counts and missing or wrong glazing. They do not prove in-game legibility or shader compilation.

For a native comparison use a fresh trial and its own Materials step. Run Ramps with the basic train, then POLARIS in PBR or Snow. Inspect all six landing shots for station name, destination, countdown, transparent panels and clear floor. The new log requires `EBM_R48_ENTRANCE stations=6 signs=12 panes=20 clear=1 pieces=286` when PBR is active and `clear=0` otherwise. Compare the text in the running game from the platform and from the walk up the ramp. Ramps holds the clock, so also check a normal departure in Ride. Keep the private map, character and captures local.

## Ends of the line

The two [buffer stops](../../Source/ElasticBandManV2/AlpineRail/RailEnds.h) follow the final measured rail segments at Zermatt GGB and Gornergrat. Each has two rail shoes, a braced beam, a central rubber pad 43.4 cm above the running surface, a white stop board with two red end markers and a separate upright mast with two contact wire clamps. The higher board carries a snow cap. The lights use the prepared paint material in a PBR trial. The basic build uses the same shapes and flat red paint. These are visual estimates. The service still brakes to its station position. There is no simulation of a collision with the buffer.

Use the [public cache](PORTABLE.md) and a fresh build of the [replay tool](POLARIS.md).

```sh
python3 Tests/Alpine/run_portable.py "$cache" --case ends
"$REPLAY/replay" stations > "$REPLAY/station.tsv"
"$REPLAY/replay" termini > "$REPLAY/termini.tsv"
```

Follow [the station render instructions](../../Art/Alpine/Preview/README.md) with `--frame 0 --station-kit --station 5 --track-ends --camera buffer`. Use 0 for Zermatt. Other views are `terminus` from behind the board, `endview` from the side and `endcab` through the leading windscreen on arrival. The last uses the default cab angles and a thin transparent approximation of the two glass layers. Use `--zoom` from 0 to 1. These are Blender views of the C++ placements.

Checks on the passenger ground found 53 supported parts at Zermatt and 54 at Gornergrat. The mast bases have nine support probes each. Ten rail contacts and two contact wire intersections were checked per end. The smallest gap to a conservative 17.40 m half-train envelope was 11.72 m at Zermatt and 12.47 m at the summit. The test sampled both coach frames at 5 cm intervals over the last 45 m. It also checked 34,560 camera sphere paths. The real vehicle ends 10 cm inside this envelope.

The [Ramps verification](../../Tools/Alpine/NativeTrial/START-HERE.md#ramp-and-terrain-test) reads a separate construction receipt for both stops. In Ride with prepared signals, check the red pair through the cab glass at both arrivals and the gap from the side of the platform. A successful build count cannot verify visibility or contact in Unreal.
