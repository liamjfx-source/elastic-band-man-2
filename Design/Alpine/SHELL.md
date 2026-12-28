# High-detail POLARIS 3091 body | V2-023A

## Body source v1

[polaris_shell.py](../../Art/Alpine/polaris_shell.py) builds the passenger body for the editable Bhe 4/6. [polaris.py](../../Art/Alpine/polaris.py) combines it with the driving ends, chassis, interior and roof equipment. The [lightweight runtime coach](COACH.md) has a separate instancing and motion contract.

The [Gornergrat Railway's POLARIS description](https://www.gornergrat.ch/en/pages/polaris) provides vehicle dimensions and specifications. The operator's exterior view of 3091 informed the sloping silver waist, warm vermilion shoulders, reflective dark window belt, opening lights and white doors. Stations, corner radii, paint values and mechanical details are artist estimates. The fleet legend uses the published uphill speed and unit number with Blender's bundled outline type. The source includes no image files, real operator logos, linked libraries or paid dependencies.

| Shell component | Meshes | Triangles |
| --- | ---: | ---: |
| Decks, sloped floors, ceiling and curved shoulders | 2 | 1,416 |
| Exterior panels, openers, glazing, hatches and trim | 4 | 61,296 |
| Four pairs of individually sliding leaves | 8 | 11,008 |
| Central concertina and gangway | 1 | 1,960 |
| Total in Blender 4.3.2 | 15 | 75,680 |

There are 19 `P.shell.*` finishes. The 28 fixed window apertures each have a lower glass pane and a separate upper slider. Each door has its own glazed opening. The openers have visible frames, catches and seals. Only the eight passenger leaves carry motion properties. The service panels, upper window panes and concertina folds are static.

## Assembly

Use metres, +Z up and X along the track. Railhead is Z = 0 and the centre bogie is X = 0. Calling `polaris_shell.build()` creates objects in the active collection and returns them with identity transforms. The meshes already contain the train-space coordinates. Keep the origins and material slots intact.

| Interface | Dimensions in metres |
| --- | --- |
| Driving ends | Join planes at X = ±14.67. Each shoulder uses the cab's 12 intervals along a 0.300 × 0.380 quarter ellipse. |
| Roof fittings | Flat seating at Z = 3.50 across Y = ±1.025. The outer shoulder reaches Y = ±1.325 at Z = 3.12. |
| Passenger floor | Z = 0.82 with ramps between absolute X = 3.00–3.73 and 5.97–6.70. The level entrance between ramps is at Z = 0.58. |
| Running gear | Floor thickness is 16 mm at the bogie pivots and 16.5 mm along the side bearers. |
| Vestibule | Door centres at X = ±4.85. The 1.74 m openings extend from absolute X = 3.98 to 5.72. Threshold ribs rise 1 mm. |
| Door guide | Each 0.87 m leaf sits outboard of the fixed fittings, inside the 2.65 m body width. Travel is 0.90 m. |

For either side, multiply `obj["slide_m"]` by a clamped opening fraction and add it once to the closed X coordinate. The property already includes the correct sign for both halves. Select the boarding side using `obj["side_y"]`. In the Blender inspection rig, −1 is starboard when facing uphill. In the Unreal pilot the handedness conversion places the platform on +Y.

The glazing uses Principled BSDF transmission. For Cycles inspection, allow sufficient transmission bounces to see the fittings and far windows through both panes. Check `P.shell.Glass`, `P.shell.Slider` and `P.shell.Lamp` after interchange. Engine material conversion, reflection quality and translucent sorting require native inspection.

## Reproduce and review

From the repository root, run the integrated fit tests in a fresh Blender process. They load the actual cab, roof, underframe and passenger furnishings. The test shares the connected-solid reader in `Tests/Alpine/test_polaris_cab.py`.

```sh
blender -b --factory-startup -t 1 --python-exit-code 1 -P Tests/Alpine/test_polaris_shell.py
```

The suite checks positive solid volume, self-intersection, attachment in both end poses, clear travel along the full guide, upper and lower window sight lines, the through gangway, shared roof samples, chassis clearance and the actual floor contacts of the passenger fittings.

Use the combined exporter in a separate process with a fresh output directory. Its assembly script prepares an empty scene and writes the GLB, editable inspection scene and inventory.

```sh
blender -b --factory-startup -t 1 --python-exit-code 1 -P Art/Alpine/polaris.py -- ../polaris-review
```

Inspect the closed leaves at frame 1, the open vestibules at frames 50 and 105, and the shut doors before dispatch at frame 143. Check both cab joints and the roof from a low platform view. These are visual and geometric checks in Blender. Route motion, collision, boarding, passengers and mobile frame time need their own native evidence.

For rollback, retain the reviewed export and restore the matching assembly sources together. The shell generator does not write to an Unreal map, modify the default launcher or replace any original character assets.
