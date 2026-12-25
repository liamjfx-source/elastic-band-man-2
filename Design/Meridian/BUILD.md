# Load Meridian into the existing world

**V2-024A · UE 5.9 · Dot's Windows integration**
Start with the same combined world used for the next play session. The branch contains source, local geometry, vehicle assets and the staging pipeline. It does not contain a cooked map. [Placement brief](PLACEMENT.md) · [Street plan](../../Art/Meridian/Meridian.png) · [Concept art](../../Art/Meridian/Concepts/README.md)

## First load

Use **preview** first. It includes the complete street network, six furnished interchanges, all four roof pads, four lifts, both cars and four ambient flight paths. Ordinary street buildings have closed, low-detail exteriors in this pass. The full bake opens their ground floors and adds trees, furniture and more exterior detail. Both passes use the same city coordinates. Use a different revision and the unmodified isolated donor for each.

1. Copy the latest combined UE project privately and record its existing branch, map, map hash, enabled plugins, input handlers and rollback shortcut. Keep Liam's active project, real profile and shortcuts unchanged. Keep the survey, derived binaries and controller diff outside the public source checkout.
2. Open the copied map in the Unreal editor with Geometry Script, Python and Editor Scripting Utilities enabled. Load the existing cells that affect the city approach, including the current resort envelope. A survey of unloaded actors cannot clear the site.
3. Run the shell commands below from the PR checkout. Python 3.12 with Shapely 2.2 is used outside Unreal. The editor scripts use the engine's own Python. Replace the two example local paths. No Fab download, Blender or new engine module is required.

```powershell
$Donor = 'D:\EBM\CombinedCandidate'
$Work = 'D:\EBM\MeridianFit01'
py -3.12 -m pip install shapely==2.2.0
py -3.12 Tools/Meridian/stage.py request $Work
py -3.12 Tools/Meridian/prepare_native.py $Donor "$Work\Overlay"
```

### Fit the turn before generating meshes

Review `request.json` and the measured live road before the survey. The study transform is a suggestion. Choose a plausible local platform Z in centimetres. Keep the transition on an available side of Meridian Road, outside Hostile City's freight approach and the current Zermatt footprint. The local link uses increasing X. For a different start or end revise the study controls and regenerate from the same source. Never modify request geometry after surveying it.

In the Unreal Python console, with the isolated donor map loaded and no PIE, set the process variable below. Use **Execute Python Script** on `Tools/Meridian/survey_editor.py`.

```python
import os
os.environ["EBM_MERIDIAN_WORK"] = r"D:\EBM\MeridianFit01"
```

The survey records existing actor bounds and collision hits in `survey.json`. Review the results, exterior terrain, road widths, both kerbs and full vertical airspace. A clear point sample does not rule out an overlapping tile. Pay special attention to unloaded cells, large landscape actors, trees, existing roads, parked traffic and the private resort surface.

Fit the **finished** profile in `site.json`, in metres relative to the selected platform datum. The survey copies measured heights where available. Empty fields are unresolved. Set the two outside toe heights from actual shoulders or new engineered fill, preserve the source turn height and ease down to platform height zero with a maximum 6.5% centreline grade. Review all five trace columns and section-to-section grades. Do not fill unknowns with zero by default. Fit foundations, exposed sides and underlying terrain where required. Resolve obstructions by re-siting or re-routing and resurveying. Never delete old actors to make the candidate fit.

Record the responsible reviewer, revision (for example `P01`) and the three clearance decisions in `site.json` only after reviewing those conditions. The pack is tied to the survey, layout and original map hashes.

### Load geometry while the native code is still building

After the survey and fit, the first geometry load can run without waiting for the Meridian C++ classes. Prepare the same `--preview` pack described below. In an isolated UE editor already capable of loading the donor, set `os.environ["EBM_MERIDIAN_STATIC"] = "1"` and `os.environ["EBM_MERIDIAN_PACK"]` to the pack folder. Run `install_editor.py` on the unchanged donor. This produces a static duplicate with roads, buildings and landing surfaces. It has no active vehicles or lifts.

After the cold build, open that exact saved duplicate. Set the pack variable in the new editor process, clear the static flag, then execute `services_editor.py`. It checks the existing geometry receipt and creates a separate `Joined_P01_Services` duplicate with the actor bound. Continue from the inspection step below. No geometry rebuild or overwrite is needed. Use separate isolated copies for any build and editor work. Never cold-build over the editor's loaded binaries.

### Integrate the controller and build the isolated project

Review `Overlay/controller.diff` against the current Windows controller. Apply the four source files and the two surgical additions in the diff on Dot's private integration branch. Keep the current controller, start menu, targeting flight, classic character, ride system and journal. The only control hook is `if(AEBMMeridianCar::Drives(*this)) return;` immediately after the existing `Super::PlayerTick`, with `#include "Meridian/EBMMeridianCar.h"`. It hands world controls to the car only while the same character occupies its seat. Do not overwrite a newer controller. Reconcile input ownership with the current private modal, ski, combat, boarding, targeting and recovery guards.

Cold-build the existing **ElasticBandManV2Editor / Win64 / Development** target with UE 5.9 and the editor closed. The native files use the project's existing Core, CoreUObject, Engine, InputCore and Json dependencies. Publish the reconciled source and sanitized hashes. Before loading, ensure the public branch and local controller changes correspond to this same candidate.

```powershell
py -3.12 Tools/Meridian/stage.py bake $Work --preview
```

The staged output is `$Work\pack_P01` for revision P01. The preparation and mesh generation can run independently of the Unreal compiler. To generate the detailed pass later, change the site revision to a fresh suffix and omit `--preview`. Optional `--compact` reduces air traffic, planting and real local lights for a lower-cost profile. Mobile performance and control support are unverified.

### Import and enter

1. Reopen the unchanged isolated donor in UE. Set `os.environ["EBM_MERIDIAN_PACK"] = r"D:\EBM\MeridianFit01\pack_P01"` in its Python console. Execute `Tools/Meridian/install_editor.py`. It duplicates the donor at `/Game/Maps/Meridian/Joined_P01` and creates original static meshes, materials, signs, ceiling lights, six landmark pins and one services actor. Generated assets use `/Game/Generated/Meridian/P01`. Avoid reusing a revision after an interrupted import.
2. Review the duplicate in the editor, including the terrain throat, lane surfaces, four roof berths, lift shafts and two parking spaces. Confirm metre scale, triangle winding, simple collision queries on generated complex geometry, normals and material compilation. Check that collision data is cooked after saves and reload. Use the existing clock's room refresh if streaming needs it. Avoid a second sun, clock or global exposure adjustment.
3. In the **duplicate only**, enable **Site Released** on `Meridian | Transit and street services` when clear. Save that level. This activates the two playable cars, air traffic and roof lifts on standalone BeginPlay. Keep the normal combined game mode. Enter from Meridian Road through Old Mills. Start at Relay Works, 215 m inside the city. No teleport or separate launcher is required.
4. Preserve receipts and previous builds. Publish source, actual integrated commit, level and asset manifest, native results and any approved binary artifact pointers. A private UE editor load alone does not establish playable status.

## Play loop and controls

| Action | Keyboard | Controller |
| --- | --- | --- |
| Board at the side, exit when stationary or call a lift | F | Face right |
| Drive, reverse, steer | W / S / A / D | Left stick |
| Brake to park | Left Shift | Face bottom |
| Lift off or descend in Skylark | Space / left Ctrl | Right / left shoulder |
| Look around, return to chase | Right drag and release, wheel to zoom | Right stick and release |
| Start or hand over a parcel while parked | E | Face left |

Start on the marked Relay Works court. The Swift follows a six-leg street circuit of about 8.32 km, plus forecourt approaches. It uses a 5,960-node guide derived from the same road centreline intersections. The windscreen points along the left lane, recalculates when you miss a junction and shows the remaining road distance. It never drives the car for you.

| Street leg | Centreline distance |
| --- | ---: |
| Relay Works to Rain Market | 871 m |
| Rain Market to Lumen Clinic | 1,275 m |
| Lumen Clinic to Pearl Exchange | 1,440 m |
| Pearl Exchange to Kite Harbour | 648 m |
| Kite Harbour to Helios Observatory | 1,375 m |
| Helios Observatory to Relay Works | 2,708 m |

These are plan distances, pending in-engine drives. The Skylark supplies the four roof berths and returns to the same street garage. Slow down, hold descend and settle on a clear road or pad. The five support points must agree. Charging is automatic while parked on a service mark. Low battery reserves limited movement so the player can return. Delivery time, best and run count belong to that vehicle's current session. They do not change the wallet, XP, save format or property ownership. Stepping out abandons an unfinished run.

The upper commuter lanes are visual traffic. The player drives and flies independently of them. Existing map integration receives six placed pins. Full atlas roads still need the private atlas to consume the transformed polylines in the pack. No autonomous street traffic, rail service, shop transactions, multiplayer driving or production release is claimed.

## Dot's acceptance record

- Capture the same pawn and wallet before boarding, in both cars, on roof exit, during lift travel and back in the original district. Check profile save and reload outside the vehicle. Inspect menu, combat, jump, camera, yellow ping, grapple, vehicle and ride ownership in both directions.
- Drive the entire road route on the left. Include kerbs, crossings, reverse, a closed door, emergency braking, an occupied exit and interrupted possession. Fly to each roof, inspect rotors, overhead obstruction, edge refusal, camera, landing and disembarkation. Call the empty lift from the opposite end and ride both ways. Check doors, bushes, headroom and closed-room boundaries on foot.
- Record collision, light, frame time, memory, streaming and visibility at player height by day and night. Capture a genuine approach, city skyline, first drive and Helios landing. Separately check the full room pass. No tests, native build, screenshots or gameplay captures were run by Astra at Liam's request.

Rollback uses the original project, level and shortcut. Omit the four Meridian files and matched controller guard together. Keep failed isolated revisions separate for diagnosis.
