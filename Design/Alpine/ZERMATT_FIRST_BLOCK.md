# Zermatt at street level

**Review study · V2-023B · 24 December 2026**

Liam asked how close we can get to enterable Zermatt and the real ski runs. We can keep real-world scale and the measured shape of a building, then fit a playable interior. Exact room layouts need separate permission and reliable plans. Select a season for piste comparisons. Grooming width, snow depth, changes in the glaciers and open routes vary. Preserve the live game, original art, R48 service and High Ridge while reviewing the idea.

## A station-area building

The [station study](https://github.com/liamjfx-source/elastic-band-man-2/blob/a4e01795248303a942369d6e4e3620b5f3dc9097/Design/Alpine/STATION_SETTING.md) retains 1,309 building exteriors. The [existing town render](https://github.com/liamjfx-source/elastic-band-man-2/blob/a4e01795248303a942369d6e4e3620b5f3dc9097/Art/Alpine/Preview/R48-Zermatt-Study.png) is a Blender reference. The [building sample](../../Art/Alpine/Resort/Source/Building111194.json) is group 111194 in the two-tile conversion. Its survey year is **2012** in the 2020 release. The body and matching roof have 96 and 44 triangles respectively. The plan is about 12.73 by 11.82 metres and the centre is roughly 82 metres in plan from the Zermatt GGB rail marker. That distance is not a walking route.

The design study proposes a ski-hire shop for this footprint. Its use, doors, fit-out and window pattern are game design choices. The survey supplies none of them. The separate [Hotel Hemizeus markers](https://github.com/liamjfx-source/elastic-band-man-2/blob/a4e01795248303a942369d6e4e3620b5f3dc9097/Art/Alpine/Preview/R48-Hemizeus-References.png) are about 68 metres apart. Neither marker identifies a doorway. Keep them separate until the building group, frontage and publicly accessible entrance can be established.

### Walk-in shop review model

[StationHire.glb](../../Art/Alpine/Resort/Models/StationHire.glb) · [anchors, dimensions, fixtures and proposed collision boxes](../../Art/Alpine/Resort/Models/StationHire.json)

The station shop is **one design sample**. The GLB keeps the original roof and the part of the building solid above the 2.96 m cut. Below that cut a rectangular fit-out uses the width and depth between the measured eave corners. Expect millimetre differences at the seam. The proposed floor is at 1,604.14 m in the local height datum. The 12.734 × 11.818 m footprint gives about 150.5 m² before subtracting walls. The outside entrance, thresholds, landing heights and pavement still require on-site alignment with the game terrain. Do not apply an automatic convex hull over the shop.

The entrance is open between oak jambs, nominally 1.80 m wide and 2.40 m high before mat and sill finishes. Three front display windows and the other ground floor bays have real openings with individual panes. A central path leads to the hire desk, with a lower counter for returns and side aisles for fittings. The ski sets, pole baskets, boot cubbies, benches, desk terminals, shutters and balconies are original geometry. Upper windows are decorative. No floors above the shop, real tenant, interactive shop stock, working tills, opening-hours logic, automatic doors or lighting changes are claimed.

To inspect the floor plan, hide **Upper_Survey**, **Roof_Survey**, **Upper_Trim** and **Ceiling** in a separate copy of the model. The supplied 38,336-triangle model is a close-range review asset. Before scaling up, share the ski and boot meshes, use material instances, simplify distant shop windows, stream the detailed fit-out near an entrance, and group the distant shell into the district's HLOD. Preserve a simple permanent entrance collision boundary while switching levels of detail.

The [geometry writer](../../Tools/Alpine/Resort/geometry.py), [shop builder](../../Tools/Alpine/Resort/shop.py) and [fittings](../../Tools/Alpine/Resort/fittings.py) use the Python 3.11+ standard library with the checked-in geometry subset. Use a new destination without existing StationHire files.

```sh
python3 -B Tools/Alpine/Resort/shop.py "$OUT/Models"
```

The model's local axes run along the frontage, inward and up in metres. The three corner anchors and threshold in the sidecar map those axes to R48 east/south/up centimetres. The native owner must compare the orientation at all three corners and import the separate visuals without a blocking hull. The proposed boxes are in the authoring frame with their full size and yaw in degrees. They are a source manifest, not cooked collision. Do not load the original closed building behind this opening.

For Dot after visual approval, verify the approach, ground height, door, overhead camera, window visibility, interactions, navigation and return route at player height on an isolated copy. Include the slope, rail clearance, ski equipment, exit through the same opening and four proposed interior interaction points. Keep UK currency and the existing ski-hire system. No new property privilege should be granted. Future public shops follow hours, while private homes need ownership or permission.

## A measured lift and descent

The [Riffelberg source](../../Art/Alpine/Resort/Source/Riffelberg.json) keeps the original way vertices. Begin with the Gifthittli chair and the lower part of piste 36. These four source lines share endpoints in the selected direction. The figures below are horizontal polyline lengths, not cable or snow-surface distances.

| Leg | OSM way | Plan length |
| --- | --- | ---: |
| M · Gifthittli chair | [22338265](https://www.openstreetmap.org/way/22338265) | 1,806.54 m |
| 36 · main return | [22941635](https://www.openstreetmap.org/way/22941635) | 2,013.70 m |
| 36 · lower turn | [332911416](https://www.openstreetmap.org/way/332911416) | 13.03 m |
| 36 · chair approach | [332911417](https://www.openstreetmap.org/way/332911417) | 96.14 m |

The descent totals **2,122.87 m**. The line up from the valley on the Gornergrat Bahn is a different service. Retain all six existing stops. Leave the lift approach from the Riffelberg platform for a separate pedestrian and snow survey. Keep the higher part of 36, the two lines of 38, the 39 branches, gondola Q and its connectors separate. A matching name is insufficient evidence that two endpoints should be joined. The source excludes explicitly closed ways. Do not treat its 261 mapped downhill segments as 261 complete or open pistes.

## Gondola network

The [gondola data](../../Art/Alpine/Resort/Source/Gondolas.json) contains nine ODbL ways in five groups. All are references for building the game. The nine do not include the seven cable-car lines, eleven chairlift lines or the separate mixed Sunnegga–Blauherd line in this snapshot. The commissioning date and operating schedule require current operator information.

| Survey group | Sections | Places per cabin in the snapshot | Proposed itinerary |
| --- | ---: | ---: | --- |
| Riffelberg Express | 1 | 8 | Furi to Riffelberg. Preserve the Schweigmatten station marker independently of the stopping schedule. |
| Matterhorn Express | 4 | 8 | Zermatt, Furi, Schwarzsee, Furgg and Trockener Steg. Keep the separate Aroleid marker. |
| Kumme | 2 | 8 | Tuftern to Tufternkumme to Rothorn. |
| Glacier Ride I | 1 | 28 | Trockener Steg to Klein Matterhorn. |
| Glacier Ride II | 1 | 28 | Italian terminal to Klein Matterhorn. The source terminal node has no name. |

Only Q is a source route code in this table. ME1–4, K1–2 and GR1–2 are local lookup keys. Apply `reverse_for_trip` to the original path and station indices together. Section ME3 descends toward Furgg in this travel direction. The source way for GR1 is also reversed relative to this itinerary. Do not infer a shared platform, through-running, connected door, reservation or intermediate stop from nearby markers. Use independent cabin geometry for the larger 28-place cars.

The Q reference has 15 plan vertices, 1,936.39 m of plan length, an altitude tag of 1,864 m at Furi and 2,582 m at Riffelberg. Its tag of 7.5 minutes converts to 450 seconds. These figures describe source tags. The 718 m difference is between the end markers. There is no surveyed cable sag, station floor, tower height or boarding permission in the line. At Riffelberg the gondola, chair and train have three different arrival locations.

To regenerate just this additional database in an existing source directory that has no Gondolas.json, run the following command with the pinned source below.

```sh
python3 -B Tools/Alpine/Resort/gondolas.py "$R48/Art/Alpine/Data" "$OUT/Source"
```

### Riffelberg cabin

[Eight-place cabin with sliding doors](../../Art/Alpine/Resort/Models/RiffelbergQ.glb) · [geometry and attachment references](../../Art/Alpine/Resort/Models/RiffelbergQ.json)

The original review model has two banks of four seats, curved glazing, a central aisle, support arm, grip and four outer ski baskets. The seat count comes from the way tags. Dimensions, red and graphite livery, fittings and movement are design proposals. No reproduction of a manufacturer's bodywork or branding is implied. The model has 4,794 triangles across nine independently named groups. No camera, power source, audio, collision, paid assets or embedded railway are present.

The door leaves are separate nodes named `Q_Door_L` and `Q_Door_R`. Their local geometry shares the cabin origin. In the authoring frame the entrance faces negative Y. The door opens out by 102 mm before sliding 588 mm to each side. The nominal threshold is 1.12 m across. `Doors_Open` and `Doors_Close` are separate 1.60-second GLB clips. Select one at a time. Keep transforms and moving basket clearance if an importer flattens the hierarchy or ignores node tracks. The 3.81 m grip offset is measured from the proposed cabin floor in the model. It is independent of station and wire elevations. The original snapshot supplies no sizing drawings.

The model, animation keys and SHA-256 sidecar can be authored offline from Python 3.11+ using the standard library. Choose a destination without those files.

```sh
python3 -B Tools/Alpine/Resort/cabin.py "$OUT/Models"
```

### How the cabin moves

[Journey and cable](../../Tools/Alpine/Resort/Native/RiffelbergRide.h) · [UE component adapter](../../Tools/Alpine/Resort/Native/RiffelbergRig.h) · [Q vertices](../../Tools/Alpine/Resort/Native/QPlan.inl)

This proposed two-terminal trial carries one local passenger at a time in a selectable seat. It stops for boarding. It does not yet simulate continuous circulation, a queue of cabins or through travel at Schweigmatten. The nominal 450 seconds covers the moving part in either direction. A 12-second acceleration ramp at each end is a game assumption. The path retains all 15 horizontal vertices. It integrates length at every plan bend and support with steps of up to two metres. Each surveyed span has a parabolic sag term. A vertical survey and clearances are prerequisites to use this on any terrain.

For Dot after site review, bring only the three Native files together into a separate private trial module with Core, CoreUObject and Engine. The code is header-only. No actor or component loads automatically. Keep the original lift and train input handlers untouched.

1. Import the cabin as distinct objects at 100 cm per metre. Preserve the moving ski baskets under the two door nodes. Use a movable, unit-scale floor root with +X pointing from Furi towards Riffelberg and +Y towards the open platform. Use two movable direct children for the door leaves. Bind closed positions once with `FRig::Bind`, using the actual R48 horizontal world origin and its yaw. The authoring GLB and UE axes differ. Do not apply both animations and procedural motion.
2. Survey supports and terminals on a disposable copy. Each `Support` contains a plan-distance fraction from Furi, the grip height in **absolute Unreal world centimetres**, and the measured sag to the next support in centimetres. Fractions increase from 0 to 1. Final sag is zero. The grip is 381 cm above the proposed floor. Do not derive wire heights by draping the line on terrain, assuming straight interpolation between map altitudes or turning every source vertex into a tower.
3. Call `Trip::Install` only after the site has been cleared for this trial. Keep the ride unavailable without a reviewed profile. Supply fresh door-sweep and landing checks through `Clearances`. Bind the existing host's permissions, fare reservation, seated pose and interaction routing separately. Call `CanBoard` before seating, then `Board` on success. A failed reservation or attach must leave the player on the platform. Do not charge a second time on a door retry.
4. `Depart` requires both landings. During the ride call `Advance` and `FRig::Apply` from the game thread. `Cushion` is a seat reference, never a character root teleport. Hold or reopen obstructed doors. `Skip` is available only in motion and still goes through the arrival checks. Keep the player seated while an exit is obstructed. `CanRelease` must precede the host's swept stand-up action. Call `Released` only on a successful placement. Preserve a safe dismount and payment rollback path on host teardown.
5. Native acceptance must include both directions, each seat, an obstruction during closing, a failed attach and a blocked arrival with retry. Check screen input, camera, sag clearance, return fare and an unskipped trip with an actual player. Do not infer verified boarding, lift physics or service from source code.

## Reproduce the source subsets

The inputs are public geometry. The base for the review branch is main `da4d6cbe88155446c84bf5cdd9e30a8a4be8d278`. The data dependency is [PR #44](https://github.com/liamjfx-source/elastic-band-man-2/pull/44) at `a4e01795248303a942369d6e4e3620b5f3dc9097`. Use its [building conversion](https://github.com/liamjfx-source/elastic-band-man-2/blob/a4e01795248303a942369d6e4e3620b5f3dc9097/Design/Alpine/STATION_SETTING.md#reproduce) to obtain the original numeric valley.npz. For a fresh extraction use Python 3.11+ and NumPy in the authoring checkout. The output directory must be new.

```sh
python3 Tools/Alpine/Resort/extract.py "$R48/Art/Alpine/Data" "$CACHE/valley.npz" "$OUT/Source"
```

The building source is millimetres east, north and up from LV95/LN02 2,624,080 / 1,094,420 / 2,800 metres. The route source is centimetres east and **south** in the R48 plan frame. Its street line was converted from the north-positive valley layer once. No elevations, world-partition positions, property rights or walkable street widths are implied. Neither source file installs anything in Unreal.

## Source notices

Federal Office of Topography swisstopo. [swissBUILDINGS3D 3.0 Beta](https://www.swisstopo.admin.ch/en/landscape-model-swissbuildings3d-3-0-beta), tile 1348-11, 2020 edition, [terms of use](https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices). Keep this credit with distributed geometry and views. The tile identifier, URL, source year and digest are in Building111194.json.

The separate Riffelberg.json and Gondolas.json databases are © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), Geofabrik Switzerland snapshot of 23 December 2026 at 21:21:27 UTC. Retain attribution, a link to the copyright page, licence and access to the database when distributing derived material. See the [upstream notices](https://github.com/liamjfx-source/elastic-band-man-2/blob/a4e01795248303a942369d6e4e3620b5f3dc9097/Design/Alpine/SOURCES.md) for the wider map and Swiss terrain obligations. This reference is for game authoring only. Do not use it for navigation. No private map, photos, licensed art, operator marks or user data are included.
