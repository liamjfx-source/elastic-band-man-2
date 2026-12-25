# R48 passenger coach | V2-023A

## Runtime model v1

The [portable coach generator](../../Source/ElasticBandManV2/AlpineRail/RailCoach.h) supplies the lightweight POLARIS Bhe 4/6 for the isolated passenger trial. [EBMGornergratRail.cpp](../../Source/ElasticBandManV2/AlpineRail/EBMGornergratRail.cpp) creates the instances. [SERVICE.md](SERVICE.md) covers tickets, boarding, motion and the return journey.

The [Gornergrat Railway factsheet](https://www.gornergrat.ch/en/pages/polaris) gives the 34.6 m length, 2.65 m width, 3.695 m body height, metre gauge, 104 seats, two wheelchair spaces and three pairs of current collectors. The cab facets, equipment locations, seat arrangement and colour choices are visual estimates. This version uses original geometry and plain colours. It needs only the engine cube and a tintable material. No operator photos, logos, licensed meshes or external textures ship with it.

| Source or input | Role |
| --- | --- |
| `Source/ElasticBandManV2/AlpineRail/RailCoach.h` | C++17 generator, 1,176 solid boxes, 13 finishes and seven movable groups |
| `/Engine/BasicShapes/Cube.Cube` | Centred 100 cm cube, 14,112 visible-model triangles before culling |
| `/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial` | Opaque material with the `Color` vector parameter |
| `Tests/Alpine/test_rail_coach.cpp` | Standalone geometry tests and optional reproducible text export |

## Placement and motion

Call `EBMCoach::build()` once when creating the train. Group by `(part, finish)` for 55 instanced batches. All coordinates are absolute centimetres in the shared vehicle frame. The origin sits between the cars at railhead height. Positive X faces uphill even on descent. Positive Y faces the platform. Convert each row with `FRotator(pitch, yaw, roll)`, translation `(x, y, z)` and scale `(length, width, height) / 100`. Keep the group origins coincident at the articulation. Apply door travel in local X before applying the car's orientation.

| Part | Pose | Travel at full opening | Instances |
| --- | --- | --- | --- |
| 0 | Uphill car | Fixed | 554 |
| 1 | Downhill car | Fixed | 534 |
| 2 and 3 | Uphill car, +Y, centred on X = 485 | −90 and +90 cm | 10 each |
| 4 and 5 | Downhill car, +Y, centred on X = −485 | −90 and +90 cm | 10 each |
| 6 | Centre tangent, bellows and shared bogie | Fixed | 48 |

Both doorways provide 174 cm of clear width from Z = 58 to 286. The opposite leaves stay closed. The floor rises to 82 cm along the ramps at |X| = 300–373 and 597–670. The aisle is 85 cm wide. The current player capsule is 76 cm across. Keep decorative boxes free of individual collision. The passenger service handles entry and exit, including the gap to the platform. The geometry checks alone do not establish a walkable moving train.

The exterior carries stepped shoulders, asymmetrical windscreens, signal lamps, two end vents, a centre bellows sleeve and roof collectors. Set destination text just outside the display at (±1682.8, 0, 323). The panel is 120 × 13 cm. Twelve tyres meet the rails at Y = ±53 and Z = 0. Five pinion housings meet the rack at Z = 7. The coupler face sits at least 23.5 cm above the local railhead to allow for a change of gradient. Raised contact strips meet the straight-wire datum at Y = ±42 and Z = 480. The current collectors, wheels and pinions are static visual approximations.

## Passenger views

The passenger windows have clear apertures beneath tinted upper transoms. The lightweight model works with fully opaque materials. Use coordinates relative to the corresponding car, including on a grade.

| View | Position in cm | Local yaw, pitch | Horizontal field of view |
| --- | --- | --- | --- |
| Shared service camera on either side | (805, ±57, 202) | ±88°, −2° | 87° |
| Panorama framed by the red headrests | (805, 17, 213.5) | 88°, −2° | 87° |
| Close window seat | (805, 89, 216) | 90°, 0° | 85° |
| Vestibule looking through a door window | (441.5, 0, 219) | 90°, −5° | 85° |

For the downhill car, negate X and mirror yaw about 90°. For the landscape on the opposite side, negate Y and yaw. The three listed views are camera suggestions. The native pilot controls the actual view selection.

## Verify and roll back

Run from the repository root with a C++17 compiler.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic Tests/Alpine/test_rail_coach.cpp -o /tmp/rail-coach
/tmp/rail-coach
/tmp/rail-coach --boxes > /tmp/rail-coach.txt
```

The optional text export contains one row per box in declared field order. Finish values are zero-based. The tests check rotated geometry, each group's physical connections, coupler clearance, straight rack and wire contacts, all 104 head pads, the continuous door sweeps, full-width openings, deck seams and camera sight lines.

Before promotion, run both directions in the isolated Windows UE 5.9 pilot. Check the platform gap, destination text, door timing and reversals, rider camera, collision, bogies and wire alignment on bends, and coupler clearance through vertical transitions. Measure frame time and draw calls on the target hardware. The box budget alone does not establish mobile performance.

For rollback, return to the previous reviewed passenger pilot and its matching coach generator. The model creates no persistent map or asset packages. Keep the original world and normal launcher unchanged.
