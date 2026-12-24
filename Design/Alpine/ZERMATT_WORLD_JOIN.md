# V2-023C — One continuous Zermatt world (issue #98)

Owner direction: replace the current High Ridge ski village, artificial pistes and lifts with Zermatt; preserve the non-ski world and current profile. Täsch-inspired main-world valley is the approach, not a second separate game. Gornergrat and Matterhorn Express base must both be accessible as real destinations, and the six stations and gondola network become normal interactions. No hidden special traversal key or duplicate wallet/inventory.

## Candidate setup and actual source measurement

The 9,453-actor native map was independently loaded into the separate Windows candidate, with the original and copy map SHA-256 `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f` unchanged. The read-only survey completed; Unreal commandlet subsequently exited 1 due to pre-existing fire-extinguisher Blueprint compile errors. Retain survey evidence, not a clean engine verdict. The private actor list is not published. The retirement selector identified 1,554 actors (831 explicit ski tags, 621 named village pieces, 102 named slope structures). 7,899 were unselected; theme park, monument, existing main gameplay markers, roads and general mountain terrain must not be retired. Selection is not deletion, and review residual furniture, interaction tags and building schedules before map save. Preserve the donor assets and existing village/shop art for reuse in the new town.

The pinned ground binary has 249,966 vertices / 498,922 faces, with a detailed central relief and coarse surrounding terrain reaching ±10,080m. Datum is 2800m above sea level. Valley geometry includes 792 ways. At source south-axis y=-302000 cm, river way 22327676 crosses x=31752.25 cm. Main-world river ends at x=45500, y=126600, water plane z=-110 cm (native survey). Proposed rigid XY offset (+13747.75,+428600) cm aligns the two rivers, no stretch or rotation. Proposed vertical offset +121144.66 cm uses interpolated source ground at the river centre; it is not a confirmed water height or dry walkable seam. Dry west lane and east pedestrian route crossing reference x=42204.84 and x=46552.26 world cm. Actual ground matching and a graded fill/ramp are required on both banks. The current height grid is too coarse for acceptance.

Phase-one extent x=-351955..407156, y=-302000..766004 source cm, all south of the main-world terrain boundary. Source +X east and +Y south are preserved. Zermatt GGB reference world XY (10788.75,174611), Matterhorn Express base (−39544.25,276148), approx 480 m beyond seam and 1.13 km straight-line apart. Six rail stops are retained at source positions and Furi is mapped. Reference positions are not verified station entrances. Kumme/northward routes which would overlap existing world are deferred to a further non-overlapping wing. Extend actual terrain and make true collision before enabling them.

## Reproduce plan and review

```
python Tools/Alpine/WorldJoin/plan_zermatt_join.py valley_paths.json route_guides.json Gondolas.json R48Ground.r48 ZermattJoinPlan.json
python Tools/Alpine/WorldJoin/select_retirement.py <private_candidate_containing_ZermattActorSurvey.json>
python Tests/WorldJoin/test_world_join.py
```

Four local Python checks passed, including source hash rejection, actual station plan and selection protection. Data: #44 a4e01795, #85 6fe61e0, #95 dda8158a; ODbL source credits retained. The native binary is the exact previously verified SHA pinned in the planner, not uploaded here.

## Native preview

`EBMZermattRegion.{h,cpp}` generates only the region terrain from the existing private R48Ground asset and R48Scree colors. It clips triangles at the bounds, retains real vertical samples, reuses shared centimetre vertices, and does not change the global lights or old map. The private candidate invokes `EBMZermatt::InstallRegionPreview(*W)` from normal Woodland StartPlay only with `-EBMZermattTerrainPreview`. No release launcher points to it. It deliberately lacks the terrain travel tags; no map or dev travel authority yet. Compile/native render and actual seamless collision acceptance remain pending.

## Acceptance order

1. Native preview build and check floor support on both seam endpoints and the two mapped stations. Do not delete old ski structures on the production map. Survey actual roads and native actors; blend dry paths and water physically, not by teleport.
2. Build village pavement and buildings from measured public shell data, with separately reviewed playable interiors; relocate approved shop fitouts/signs and NPC markers. Fit GGB entrance/platform and Matterhorn Express base/apron. Ensure riverbank access and return paths.
3. Refactor R48 to operate under the single normal world controller and pawn. Retain tested rail schedule/doors, integrate fare and kit with authoritative backpack/save. No separate trial wallet. Install verified gondola profile only after measured terminal/cable/deck clearance. Only then enable service.
4. Extend minimap and expanded map using one transform, proper ground tags and native trace safety. Disable old piste/lift markers, triggers, snow/gear controls only where replaced by validated new routes; verify all non-ski districts, park rides, hospital and saves. Remove the original ski village and slopes from the candidate after these checks; keep original map preserved for rollback. Publish only when actual playable routes have passed.

## 21:39 onward: owner flexibility and native evidence

The unrotated first terrain preview compiled and actually ran in normal Woodland game mode: 149,338 vertices, 297,657 triangles, all 8 station trace heights matched exactly (exit 0). West seam floor difference -458.75 cm and only 1/2 two-sided trace pairs, so no walkable connection yet. Owner authorized layout adjustments after seeing the plan. A 35° rigid turn around the river seam preserves actual distances and gives an alternative whole-network placement. The source guide contains 327 lines including the valley alignment; full segment/rectangle intersection tests show zero of the 326 other routes intersect the existing protected main-world rectangle, and all ten #85 gondola/mixed guide routes clear it. The one intentional valley rail overlap is the approach corridor. Source data and 6 portable tests pass. See `plan_zermatt_wide.py` and the opt-in `-EBMZermattWideJoin` geometry. Initial rotated native collision smoke rejected all 8 sites despite successful compile and 163,928 vertices / 326,114 triangles: **do not deploy**. Diagnostic in progress; first unrotated preview remains verified. Ground seam, station access, routes, actual service, and the ski-village retirement are still pending.

## 22:10 static-mesh terrain and surveyed town

The rotated terrain was exported in 55 static-mesh tiles (325,716 triangles, 2 km local origins) and all imported into native UE 5.9 with source bounds checked. Static FBX archive SHA-256 `9b12403194a5e4433b50510e6059b08f3ebd39b5173a669c8ed7979f02defce0`. Exact source triangle support checks pass at all eight station coordinates. For the town, 1,309 surveyed shells were fitted to relief, with 25 conflicting main-world footprints withheld and one ski shop reserved as an enterable building. The resulting 1,283 visual shells plus noncolliding illustrative windows are 104 static chunks, all imported. Archive SHA-256 `c272afc80b67a4f883325162db5550e3451f080c194d1d25eb504ea025a016c9`. Exterior shells are not represented as enterable buildings. Licensed original asset binaries and private project content are not committed here.

The native editor placement trial yielded no usable Pawn traces and was rolled back with no map save. The native static runtime fallback compiled; first trial spawned 55 actors but failed all eight traces, and emitted SetStaticMesh mobility warnings. A corrected retry temporarily sets each component movable, assigns and verifies its mesh, then switches it back to static. Keep all flags off in production until verified. The existing ski map remains intact. The new rail civil source is staged, not enabled. The OSM street skeleton measures the connected seam-to-GGB route at 812.23m and GGB-to-ME1 route at 1,320.76m; the GGB mapped node needs a real ~16.67m entrance connector, and the seam a graded apron. Neither route is yet constructed nor traversability-tested.
