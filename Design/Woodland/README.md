# V2-013B: Woodland starter route and first town street

This is the schema v2 blockout input for the first native Unreal slice. It supersedes the 013A layout only; it does not generate a map or change the running prototype. Relevant Game Plan chapters: 01, 02, 05, 06, 11 and 13.

## Validate the source layout

```sh
python3 Design/Woodland/validate_layout.py
python3 -B -m unittest discover -s Design/Woodland -p 'test_*.py'
```

The 255 × 132 m reservation contains 17 waypoints, 17 links, five station footprints and six pickup markers. The measured trial route is 177.4 m including the detours to one log, all three scrap pickups, the mill action point and the workbench. The marked hospital recovery point to the tent is 197.3 m. These are graph and marker distances, not Unreal playtest results.

## First playable route

1. Start at the tent with an empty inventory and no equipment. The glade has two separate fallen-log placements; the stone patch is optional.
2. Cross the 12 m channel on the protected bridge. In the pullout on the east bank, collect one piece of scrap from each of three individually placed markers: `scrap_a`, `scrap_b` and `scrap_c`. Their access spurs are on dry ground and off the through path. The first-axe recipe needs one log processed into two timber and three scrap. The pickup and transaction implementations remain gameplay-owned.
3. Process at the covered sawmill, then craft at the workbench. The signed encounter is a separate branch from the bench and never gates the starter loop or the town. The 10 m enemy separation envelope is a blockout reservation, **not** an implemented leash.
4. Follow the safe junction to `town_exit`, the gateway onto Old Terrace Road. Past it are the shop/loot-securing frontage and Town Hospital **F111**, with a separate clear recovery marker facing the street. There is no hospital in the woods. The frontage and recovery points are distinct; the placement does not introduce shop transactions, secure storage, fees or save rules.

## Contract for 013C and the Unreal lead

- Positions are map-local centimetres: +X forward, +Y right, +Z up. `tent_start` is the local origin. Apply one explicit rigid level transform to geometry, positions and front yaws. Treat Z values as ground or deck surface; derive pawn spawn elevation and test the full capsule natively. `front_yaw_deg` is the exterior-facing direction of the station; it is not the player’s look rotation.
- Build the two ramps and bridge deck with continuous walkable collision: deck top is Z=80 cm, water surface Z=-110 cm, bed Z=-240 cm. A trail width is its full width, and `pavement` is a walkable link rather than a vehicle road. The Python validator uses conservative footprint clearance and straight access spurs, not Unreal navigation.
- Bind the five station IDs and the six pickup IDs once. `stations.clinic` preserves the stable legacy data key, but its physical location and atlas identity are F111 on the first town street. Use `recovery_spawn_cm` as the exterior clear-floor reference and face the recovering pawn towards the street. The gameplay lead owns the change from the current hard-coded prototype recovery location.
- `Content/Python/setup_v2.py` does not consume this data, and the current `AEBMGameMode::StartPlay` creates prototype actors. Keep generated layout and the prototype separate until the lead switches the world entry and recovery binding. Do not lay new actors over the prototype's tent, hospital or player start. An asset-free old-demo smoke test is not acceptance of this layout.
- In Unreal, verify level-1 empty-inventory axe crafting without combat or elastic abilities, both bridge directions, door/threshold and slope collision, actual enemy retreat behavior, first-street recovery and shop approach, and landscape/portrait camera visibility. Record engine, commit, collisions and results separately.

The source validator and tests do not compile Unreal, import assets, generate a map, copy V1 code, or test in a browser.
