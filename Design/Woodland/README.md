# Option D Woodland starter layout

V2-013A delivers one deterministic blockout blueprint for the native Unreal level. It is layout data, not a new `.umap` or proof of gameplay. All dimensions, directions and names below are provisional within the approved woodland-to-town plan.

## Files and checks

- `starter_layout.json`: Unreal-local centimetres, stable waypoints, traversable links, footprint reservations, activity placements and tutorial order.
- `validate_layout.py`: dependency-free structural and geometry checks. It does not access the editor or mutate levels.
- `test_validate_layout.py`: positive and negative regression fixtures.

```sh
python3 Design/Woodland/validate_layout.py
python3 -B -m unittest discover -s Design/Woodland -p 'test_*.py'
```

A 200 × 132 m reserved slice gives 14 waypoints, 14 links, four station footprints and three gather markers. The safe tent-to-workbench route via logs, bridge and mill is 121.9 m along trail centrelines. The safe clinic-to-tent return is 165.8 m. Distances are not measured Unreal walking times.

## Route and art cues

Start at the woodland tent facing down the path. The first glade holds two log markers; a stone patch on the bend is optional. Continue over one short bridge to a covered sawmill, then reach the separate sheltered workbench. Use a warm tent light, the working sawmill roof and a bright workbench lamp as orientation cues. The river, mill wheels and white clinic sign should read from player height. These are cues, not additional dependencies or imported assets.

A signed side trail beyond the workbench leads to a beginner encounter. The player can retreat to the workbench or take the safe town path without entering combat. The clinic frontage is on the opposite branch, outside the encounter footprint, with a continuous path back to the tent. This file reserves spaces only: the gameplay owners decide the first free gathering action or tool path, crafting recipes, attacks, aggro, recovery rules and saving. Starting at £0 with no equipment must remain viable; the clinic marker does not set a fee or world ownership. The tutorial route is optional guidance, not a mission gate.

## Native integration handoff

1. Use an explicit level anchor transform. The tent trailhead is local `[0, 0, 0]`, +X is the initial look direction and +Z is up. Transform all positions, building footprints, bridge endpoints and yaw together. The coordinates mark ground or deck surface, not the actor pivot. Derive PlayerStart height from the actual pawn capsule and ground trace.
2. Make walkable splines from safe links with the stated width and deck at Z=80 cm across the 12 m water channel. Bed Z=-240 cm and water Z=-110 cm reserve vertical space; the values do not implement swim or damage. Use physical bank/deck collision, edge protection and return routing. Don't introduce an ability requirement into the novice route. Verify slope roll-off, actual collision and navigation in Unreal; the data check only measures each line segment and conservative footprint clearance.
3. Face doors toward the listed interaction marker yaw, then test standing clearance and visibility using actual building meshes. Workbench and sawmill have separate use points. Keep the exterior route unobstructed and the clinic frontage reachable without crossing the encounter.
4. In the existing Unreal level pipeline, bind resources/stations to the gameplay team's objects and keep stable layout IDs for updates. Avoid spawning a second tent, hospital, PlayerStart or other overlapping prototype actors if the baseline still generates them. This handoff does not change any runtime registration, asset references, or shared gameplay source.
5. Native acceptance: start and leave the tent at level 1; reach logs, mill and bench without an elastic move; walk across both bridge ramps in both directions; approach the encounter warning, retreat safely, and confirm an enemy can't pull the player into combat on the main road; reach the clinic after recovery and walk back to the tent; check camera clearance, collisions, labels and mobile path readability in the Editor when runtime work is ready. Record results against the actual engine and commit.

No browser testing, Unreal compile, asset import or Play-in-Editor was performed for this data-only task. No assets or code from V1 are bundled here.
