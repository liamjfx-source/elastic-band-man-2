# Sky Ways

**Keep provisional Meridian M02 services off.** Source for a separately admitted city. Dot owns the site, approach, atlas, geometry, clearance, import, build, performance and release decision.

## What Liam sees after integration

Airborne taxis follow the four existing loops above the glass towers. Broken pairs of light rails trace their direction. The open centre preserves a view of the vehicles overhead. The passing cab is 3.24 m above each projection and the older commuter shuttle is a further 10 m up. Longitudinal light moves along the 21.6 m strokes. The one, two, three and four tick marks on each side distinguish the ice-blue, pink, mint and gold lines.

There are six double-sided addresses above the original cab signs, numbered in the existing service order. The player can read **Relay Works**, **Rain Market**, **Lumen Clinic**, **Pearl Exchange**, **Kite Harbour** or **Helios Observatory**. These are permanent names. They do not promise that a departure is available.

Open the original picker. A gold light marks the starting stand. A cyan inward pattern identifies the chosen destination. While landing, the moving light follows the cab down. A return points outwards in pink. A hold shows amber double bars. Selecting Moonbus suppresses flight guidance. The cab, its existing HUD and its booking result stay authoritative. This adds no vehicles, calls, clocks, input, light actors or new fares.

## Isolated source staging

1. Start from an untouched private candidate with the #104 plan and the original Aurora T01 taxi. Use the existing reviewed site controls. The active service and any collision review remain separate. No map writer or map dependency is included. Do not activate services on a preview for this addition.
2. Copy `Source/ElasticBandManV2/SkyWays` to the original module and select **one** patch from `Tools/SkyWays`. It edits only `MeridianTaxi/EBMSkyTaxi.cpp`. HOST.json gives the expected LF source fingerprints.

| Existing host | Use |
|---|---|
| #109 `6e2c477a152d8bce89bbf6c30072635d423118d1` | after_109.patch |
| #141 `22e83c98a3ea5ffcfbbf5ef25cc748d564bb4c0c` including modules.patch | after_141.patch |
| #150 `2bb24e85f4316765373ffd533224f7689410ad32` over #141 with or without #147 | after_150.patch |

For a newer native donor, retain the include, join immediately after the cab service starts ticking and display immediately after the cab updates its trip. With a bus retain both bBus guards. Leave all checks before and after those sites intact. Keep #109's existing release guard and destruction path. The visual controller and its mesh components belong to the taxi actor. Build Development Editor with UE 5.9 and UHT. The existing Environment day-night header is required.

3. Stage the three original Python files beside `Tools/Meridian/forms.py` from #104 `3843b8a736fe376f4d3a74446e413ceb8fd020ef`, blob `db9b41e0551ab549a147d9e6b7942a281bca6a7a`. No M02 pack is needed to generate the signs. The original #163 stroke alphabet is embedded. In the disposable editor outside PIE use the existing Python and Geometry Script plug-ins to execute `Tools/SkyWays/import_editor.py`. It creates 14 meshes and one opaque material under the new `/Game/Generated/SkyWays/A01`. Include the folder for private cooking. Existing output is refused. Start a fresh copy if interrupted.
4. Only after a city release, add `-EBMSkyWays` alongside the cleared taxi options. Add `-EBMSkyWaysStill` to turn off the travelling highlight and rotation. This is automatic below 0.6 traffic density and on Android or iOS. The ring still follows the cab's altitude. There is no data migration. To undo, remove these options or reopen the preserved earlier build. Branch base `4b319db56c1ae712c9e8dddd6a9edead192c445a`.

## Native review for Dot

- The off case, an unavailable taxi, invalid transform, mismatched port identity, wrong lane height or missing art must add nothing. Zero passing-cab density must produce no lane markers. A static obstruction skips just the affected marking. This check is for scenery. It never substitutes for a flight or passenger clearance.
- On a cleared site review all four directions, curve omissions, height relative to real passing cars, address legibility and door clearance at all six stands. Review orbit views from the spiral road, Clock Garden and the lift. Confirm dusk response with a single active environment clock. Missing or duplicate clocks use the daylight gain.
- Confirm picker, cancel, boarding, skip, occupied landing, normal touchdown, return and street journey. Look for orphan projections on site unload. Markers have no collision, shadows or gameplay callbacks. The original charge, rider, route checks and arrival events are unchanged.
- Four instanced mesh layers cap at 88 segments each or 34 reduced. Six address blades and four reused markers have distance limits. Budget the creation-time static checks and per-trip visibility in native profiling. No performance claim, image or play result by Astra.

Only public original sources are delivered here. Private maps, licensed assets, game data, launcher and earlier saves stay with their existing owners.
