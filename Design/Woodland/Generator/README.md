# V2-013C: Independent native Woodland blockout

Source candidate to generate the approved schema v2 layout in Unreal Editor. It does not replace the existing Woodland level, edit the startup map, or touch shared gameplay/editor setup. Game Plan chapters: 02, 03, 06, 10, 11, 13.

## After the native Editor build

1. Build and open the V2 project in Unreal Editor on the authorised Windows host. Python Editor Script Plugin and Editor Scripting Utilities are enabled in the project. Save any dirty maps and stop PIE.
2. In **File → Execute Python Script**, run **Content/Python/generate_woodland_013c.py**. Use Unlit view for the first visual survey. The generator uses the engine's basic cube only. The Output Log reports the map path, actor count and fingerprint.
3. The generated map path starts with **/Game/Generated/Woodland/Woodland_** and ends with a fingerprint. It explicitly uses the engine GameModeBase override: the project default EBMGameMode would generate the old prototype actors on StartPlay. This new level is a geometry preview, not a playable build.
4. The same input and transform open and check the same map without adding actors. Changed input or transform creates a different, separate map. Existing partial or edited output is rejected; inspect the specific generated asset if a failure occurred. The generator never deletes levels or actors, and refuses to switch away from a dirty map.
5. For a rotated placement, import the entry module in Editor Python and call generate(Anchor((x, y, z), yaw)). Translation is in cm and yaw in degrees. The layout is validated before editing the world.

Epic API references: [LevelEditorSubsystem](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LevelEditorSubsystem?application_version=5.7), [EditorActorSubsystem](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorActorSubsystem?application_version=5.7), [WorldSettings](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/WorldSettings?application_version=5.7), and [EditorLoadingAndSavingUtils](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/EditorLoadingAndSavingUtils?application_version=5.7). Verify the actual installed UE version when testing.

## Geometry and handoff

- Two colliding banks stop at the channel. The bed collides; the water is a non-colliding visual placeholder with no swim or damage behaviour. The ramp and bridge upper surfaces are calculated from the validated coordinates, not mesh pivots. The deck underside is above the required clearance and the walk surfaces overlap slightly at seams. Native capsule clearance and edge handling still need testing.
- Trails, bridges, station and pickup approaches, guard proxies and footprint pads have stable IDs. Static floor solids use BlockAll. Water and building footprint pads are non-blocking. The pads reserve geometry for 013D without creating finished façades or interiors.
- Actor tags include EBM_WOODLAND_013C, EBM_ID, EBM_ROLE and EBM_LAYOUT. Station and pickup positions are ground references. Station yaw faces outward. Resources have kind/quantity tags. Hospital F111 has a separate hospital.recovery marker, oriented towards the street. Only preview PlayerStart is raised, based on the 90 cm prototype half-height plus 6 cm margin.
- The lead owns runtime binding. Convert each marker to exactly one gameplay actor or service, bind recovery at F111 using the real capsule and prevent the previous world spawn path from duplicating actors. Encounter spawn, warning and retreat markers are not AI, encounters or leash code.

## Verification

From the V2 checkout:

    python3 Design/Woodland/validate_layout.py
    python3 -B -m unittest discover -s Design/Woodland -p 'test_*.py'
    python3 -B -m unittest discover -s Design/Woodland/Generator -p 'test_*.py'

Native checklist when the Editor is available:

1. Record engine version and commit. Generate the isolated map, then reload and run the generator again. Confirm actor IDs, collision profiles and game mode stay unchanged and no duplicate or dirty actors/maps appear. Separately open the old prototype; it must be unchanged. Attempt generation from a dirty scratch map and confirm no map switch.
2. Traverse both bridge ramps and the guarded deck in both directions without jumping, using the real player capsule in an integration test. Check camera clearance and the playable boundary. A greybox channel is not yet playable water; check edge handling before enabling gameplay.
3. Follow the dry path from the tent through all three scrap markers to the sawmill and bench. Check the separate safe shop, optional encounter retreat and F111 recovery approach from player height.
4. After the lead binds gameplay, start with empty inventory. Collect one log and three scrap, process two timber, craft the first axe without combat or elastic moves and verify recovery at the F111 street marker. A compile or old-prototype smoke test is not acceptance of this new Woodland.

Tests here verify schema, geometry and identifiers, not Unreal compilation, saving, physics, lighting or gameplay. No generated map or private model is included.
