# V2-026A lighting for the existing world

This source candidate adds an optional `AEBMDayNightCycle` actor. One game day takes 3,600 real seconds. Its equinox sun follows the existing noon orientation, warms near the horizon and fades below it. The skylight cools at dusk and optional height fog thickens most at dawn. Home lights have staggered bedtimes. Public lamps stay on through the night. These visual schedules do not control building access.

**Evidence boundary** — Portable rules and mocked Editor checks can run on a source checkout. The UE actor, automation tests, material compilation, real camera exposure, native map integration and performance still need verification on the Windows project. This change includes no map, launcher, imported content or project renderer changes.

## Native integration on a private copy

1. Coordinate exclusive use with the native owner. Identify the current persistent level from its actual launcher and latest receipt. Preserve the working project, earlier levels and shortcuts. Port only this branch's new environment files to a separate compatible copy. Do not regenerate the world.
2. Build the Editor target from the project root with `.\Build-Unreal.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.9'` or the equivalent local UE 5.9 installation. In the Automation window run `EBM.Environment.ClockAndRooms` and `EBM.Environment.BindAndRestore`. The second test uses a transient world to check binding, a manual override, a low-cost fixture and rollback.
3. In a duplicate of the existing level, check the actors below. Place **EBM Day Night Cycle** in the persistent, always-loaded layer. Keep a single controller and exclude it from spatial streaming. Only standalone play or single-player PIE activates it. Duplicate or invalid required bindings log a warning and leave the lighting untouched.
4. Start at noon. Verify that the daylight matches the unmodified copy before testing the other hours. For repeatable shots, call `FreezeClock(true)` and `SetHour(Hours)` on the actor from a temporary Blueprint in the test copy. Alternately set **Start Hour** before PIE. `GetHour()` reads local game hours. The clock uses undilated real time, so a paused world catches up on resume unless explicitly frozen.
5. After loading or unloading a district call `RefreshRooms()` once from the streaming completion event. This rebinds room components in the loaded world. It does no actor searches during ordinary ticks. The global light rig must remain loaded.

| Existing actor tag | Required setup |
|---|---|
| `EBM_VISUAL=light.Sun` | Exactly one movable directional light, Atmosphere Sun Light enabled, positive intensity and noon pitch between −85° and −18°. Keep the existing Sky Atmosphere. |
| `EBM_VISUAL=light.SkyFill` | Exactly one movable sky light with positive intensity. Check that its capture or cubemap gives useful night fill. The actor makes no new capture requests. |
| `EBM_VISUAL=light.Fog` | Optional single movable exponential height fog. Its current density and inscattering luminance set the noon baseline. Cubemap or volumetric overrides can mask the colour adjustment. |

The public Woodland generator already assigns both required tags, with a −34° sun, 18,000 lux and 0.85 sky fill. Verify the actual copy independently. Keep camera exposure, regional grading and the pickup chase view intact. Do not apply a global exposure offset to fix one district.

## Light the room behind the glass

Use dedicated, decorative components only. **Never opt in a player-operated switch, interactive fitting, emergency light, moving vehicle or underground light.** The component tag is separate from the actor tags above. `EBM_MANUAL` on the actor or component excludes it. A changed fixture intensity releases control until the next restart.

| Component tag example | Intended placement |
|---|---|
| `EBM_NIGHT=Home.terrace.01` | Lamp shade inside a furnished upper flat. Give adjacent flats different IDs so their schedules vary. |
| `EBM_NIGHT=Public.corner.front` | Shop soffit or non-interactive shelter lamp at the street. |
| `EBM_NIGHT=Public.freight.bay03` | A dimmer, cooler pool around a loading door. Keep hostile routes distinct. |

Assign one tag per component with an ASCII ID of 1–80 letters, digits, hyphens, dots or underscores. A fixture and its visible shade share the exact tag. Room lights never toggle actor visibility.

- For an emissive shade, use a static mesh component with a material exposing a global scalar **EBM_Night** defaulting to zero. The actor creates a transient instance on matching slots and varies the scalar from 0 to 1. Existing dynamic instances are skipped. Keep the actual glass, furnishings, window frames and collision unchanged.
- For nearby light spill, optionally tag a separate, movable, shadowless local light with positive authored night intensity. Keep its attenuation inside the room and check for wall leaks. Desktop updates at 4 Hz with up to eight such lamps within 50 m by default. The nearest lit groups have priority. Lighting fades toward the distance and budget edges. Android, iOS and **Low Cost** update at 1 Hz with emissive surfaces only for these tags. Untagged lights remain outside this budget.
- To make the optional original materials, run `Design/Environment/create_diffusers.py` once via **File → Execute Python Script** in a clean, compiled UE 5.9 V2 copy outside PIE. It creates only the four packages in [manifest.json](manifest.json). Apply an instance manually to a diffuser surface behind the glazing. Never cover a clear window with an opaque lamp material. The provisional outputs need calibration in Lit play.
- The generator checks the new package names before creation, refuses overwrite and records file sizes and SHA-256 hashes in `Saved/EBMDayNight/diffusers-v1.json` after save. If interrupted, inspect the partial packages privately and start from the clean copy. Asset readback alone cannot validate shader appearance.

## QA and rollback

Capture matching player-height views at 06:15, 12:00, 18:15, 20:00, 23:30 and 02:00. Check the original hero, a furnished shop interior, the manual hospital switches, the pickup cab and a freight entry. Walk across streaming boundaries and retry with Low Cost enabled. Inspect exposure, legibility, window glare, light leaks, threshold popping and shadow stability. Compare `stat unit`, `stat gpu`, `stat scenerendering` and Insights captures on the same route and hardware before considering higher budgets. Test mobile on real devices.

`StopCycle()` and EndPlay restore the captured rig and still-owned room bindings. For a full rollback reopen the earlier verified map and executable. The public source baseline before this lane was `a2d925da8b33662b528b8771c3397b3530a1fad9`. Publish only rights-cleared outputs with a sanitised manifest and verified private receipt references. Never upload private maps, licensed packs or raw logs to this public repository.

### Portable checks

Run from the repository root on a C++17 host with Python 3.9 or newer.

```sh
mkdir -p Saved
g++ -std=c++17 -O3 -ffast-math -Wall -Wextra -Wconversion -Werror -pedantic -fsanitize=undefined -fno-sanitize-recover=all Tests/environment_day_night.cpp -o Saved/environment_day_night
Saved/environment_day_night
python3 Tests/environment_diffusers.py -v
```

The C++ tests cover clock wrap, invalid inputs, dawn and dusk continuity, room schedules and distance budgets. Python exercises a mocked graph builder and the repository's existing generator tags. Neither runs the engine.
