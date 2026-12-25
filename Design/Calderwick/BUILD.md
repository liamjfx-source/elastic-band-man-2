# Load Calderwick into a preserved copy

**V2-025A · Windows UE 5.9 · Integration and all QA with Dot**

The package is a candidate. No compile, playtest or local level edit has been performed by Astra. Retain the current combined donor, its launcher, original level hash, previous loaded builds, real profile, private dependencies and all player edits. Start on a separate copy and use a disposable profile. Public main alone does not contain the F world.

## 1. Review before staging

The [site brief](FIT.md) and [street plan](../../Art/Calderwick/Calderwick.png) use the existing hostile freight entrance and the 220.2 m boulevard in #37. Keep the eight surface blocks and the B1 lift, original spawns and Overseer. No need to recreate those levels. Reconcile the current combined world with #99, #100 and #101 before adding the next district. Confirm the active game’s real controls, level name and terrain bounds.

Use a short path for the isolated project and work folders on Windows. The package reader understands drive-letter and UNC long paths. Unreal's own package creation can have tighter limits.

The existing project must have Geometry Script, Python and Editor Scripting Utilities enabled. Use Python 3.12 with Shapely 2.2.0 **outside** Unreal. Use the editor's own Python inside. No UE binaries, external textures, additional paid assets or external network dependency are required by the new forms.

In PowerShell, start at the PR root. Replace both example paths. Keep the work folder outside the PR and donor.

```powershell
$Donor = 'D:\EBM\HostileIntegration'
$Work = 'D:\EBM\CalderwickSurvey01'
py -3.12 -m pip install shapely==2.2.0
py -3.12 Tools/Calderwick/stage.py request $Work
py -3.12 Tools/Calderwick/prepare_native.py $Donor "$Work\Overlay"
```

The public files already include the local plan. To re-author after altering layout, run `plan.py` and `depths.py` in that order, then `atlas.py` and `objects.py` from the same tool folder. Export the SVGs with Inkscape for PNG review. Neither map sheet is a fixed installation position.

## 2. Native overlay and read-only survey

Review `Overlay/controller.diff`. The existing Use handler retains priority for modal screens, other transport, active rides and the original B1 lift. The isolated overlay adds the class include and `AEBMCalderwick::TryCityUse(this)` at that dispatch. Copy the new Calderwick folder and reconcile only the two hook additions on the private integration branch. If the #37 anchor has changed, apply the same local call in the current equivalent handler. Keep all newer camera, menu, stretch, travel and save code. Cold-build the existing **ElasticBandManV2Editor / Win64 / Development** with the isolated editor closed.

An optional `Overlay/exposure.diff` is generated only on the exact earlier #37 exposure expression. It passes the ordinary camera target through `AEBMCalderwick::InteriorExposure(this, existing)`. Review this in the existing camera owner's update on Dot's copy. In newer camera code, call that function in the equivalent on-foot branch only. It uses occupied halls, open ground floors, passages and bridge limits to select the same two interior levels as #37. A missing host or outdoor location returns the earlier value. Retain the original easing, controls and all specialist camera modes. If the active build has a replacement exposure system, integrate its room volumes through that owner.

The standalone capture needs the new survey subsystem on this private copy. The existing project already depends on the Unreal JSON module. Keep all other startup settings, map arguments and runtime terrain flags from Dot’s connected build. Do not use the live launcher or a real save profile.

Review the proposed placement in `request.json`. The origin is an adjustable local platform datum in centimetres. Yaw rotates the new district about it. The first cross-section must meet the real boulevard heading and asphalt exactly. Reroute via `wards.py` if needed. The last cross-section meets the new level platform. Preserve paths to the existing freight quarter. Review existing terrain and introduce fill at the perimeter where required.

Open the saved donor duplicate with affected cells loaded, with no PIE and no dirty map packages. In its Python console set the folder. Then run **Execute Python Script** on `Tools/Calderwick/survey_editor.py`.

```python
import os
os.environ["EBM_CALDERWICK_WORK"] = r"D:\EBM\CalderwickSurvey01"
```

Inspect `survey.json`. It includes actor bounds, height probes, original map hash, old hostile markers, B1 lifts, civic sites, underground anchors, overhead clearance and the road profile. Unloaded cells and empty surface hits cannot establish clearance. Inspect Crown Fell through 640 m above datum, galleries through 124 m below and the outside banks to 36 m laterally. Retain adjacent air routes, Copper Dunes, Meridian and Zermatt.

### Capture the live terrain on the copy

The editor writes `site_editor.json` as a reference only. With the copied editor closed, use a new `Saved\CalderwickSurvey` directory in the disposable project for the actual runtime capture. Resolve the appropriate editor executable and the existing Zermatt flags from that build’s launch line first.

```powershell
$Capture = Join-Path $Donor 'Saved\CalderwickSurvey'
if (Test-Path $Capture) { throw 'Archive earlier private survey before proceeding' }
New-Item -ItemType Directory -Path $Capture
Copy-Item "$Work\probe.json" "$Capture\probe.json"
$SourceMap = (Get-Content -Raw "$Work\survey.json" | ConvertFrom-Json).source
# $EditorExe and $ConnectedFlags must refer to this connected build.
& $EditorExe "$Donor\ElasticBandManV2.uproject" $SourceMap -game @ConnectedFlags -EBMCalderwickSurvey -log
```

In the non-shipping standalone session let the combined terrain, #37 and road cells load. A one-shot timer at 25 game seconds records the topmost Pawn collision along each probe plus intersecting actor bounds. It never moves the player or exits the game. Confirm the relevant streamed content is loaded at capture time. If coverage is incomplete, correct the load state and repeat in a fresh folder. Close normally after the log confirms output.

```powershell
Copy-Item "$Capture\runtime.json" "$Work\runtime.json"
py -3.12 Tools/Calderwick/runtime_fit.py $Work
```

Review `live_profile.json`, the actor bounds in both captures and all differences. Its surface heights are relative to the requested datum. The first row is 5 cm behind the old triangle edge. The outside shoulder probes sit 5 mm inboard. A missed first seam, wrong pavement tags, missing B1 console, stale package or changed probe will block the fit. Ground traces alone cannot clear underground rooms or aerial approaches. Confirm loaded road widths and actual material surfaces, rail and utility crossings, slope changes, the city footprint and runtime mountain limits before setting `runtime_reviewed`.

For a proposed design profile run `py -3.12 Tools/Calderwick/road_design.py $Work` after the paired capture. Read `engineering.json`. It identifies every observed actor and missing sample, marks proposed fill, and fits a smooth raised profile above the measurements when the two endpoints allow it. High hits can be structures. Review both the rendered edge and the Pawn collision at the join as Dot did on Meridian M02. If either is obstructed, reroute. The tagged road and both original shoulders must really be present. The tool never marks a station surveyed in the absence of a hit.

Adopt or revise the proposed `approach` and `support_base_m` in `site.json`. Confirm support and set `support_reviewed` only after checking the underside against existing terrain, the entrance and the 16 lower floors. A common base 1.5–23.5 m below the city datum must leave 60 cm of material below the lowest verge. Final verge toes are −0.03 m. Endpoints are fixed. Use the original site draft and keep the engineering worksheet for traceability.

In `site.json` enter the reviewed surveyor, exact verified old road label, clearance decisions and an unused revision such as C01. Fit the road and both verge heights in **local metres**. The first row carries the 11 measured elevations across original asphalt and shoulders. The final row is level, at road Z zero. Use a maximum 6.5% centreline grade. Resolve all missing levels with measured or explicitly engineered support. If the alignment or map changes, repeat the survey in a fresh directory.

## 3. Bake the measured candidate

```powershell
py -3.12 Tools/Calderwick/stage.py bake $Work --preview
```

The preview includes the streets, main approach rooms, all 12 civic sites and their gameplay spaces, all 16 lower floors, Crown Fell and the security machine. Secondary addresses off the high street use sealed street fronts. A detailed bake omits `--preview` and opens public ground floors. Residential doors remain private and upper floors have exterior treatment. For a lower-cost variant try `--compact`. Use a fresh site revision for every import.

## 4. Import and bind

The geometry-only option sets `os.environ["EBM_CALDERWICK_STATIC"]="1"` on an independent copy after a complete survey if the gameplay integration is being revised. Never rebuild loaded binaries.

Reopen the same saved donor after building and set the pack folder in the editor. Run `Tools/Calderwick/install_editor.py`.

```python
import os
os.environ["EBM_CALDERWICK_PACK"] = r"D:\EBM\CalderwickSurvey01\pack_C01"
```

The result is `/Game/Maps/WoodlandScenery/Calderwick/AssetShowroomHostileCity_Calderwick_C01` with assets in `/Game/Generated/Calderwick/C01`. The name preserves the district substring used in the older B1 exposure and combat code. The donor remains separate. Audit newer map-name conditions, especially negative-Z fall protection and #37's old exact E/F smoke suffixes. Preserve the actual 26 earlier spawns independently of the district.

If an inherited low-height rescue condition would fire inside the new vaults, narrow only that condition in the private integration branch using `!AEBMCalderwick::InsideVault(this)` for the current pawn. The helper recognises occupied rooms and corridors at their measured elevations, with a live host. It does not apply to the space underneath, to the previous B1 or to a whole rectangular region. Keep normal falling, hospital recovery, KillZ and world bounds protection intact. Confirm the deepest installed floor and camera stay inside the engine’s valid range.

If a static duplicate was created first, load that unchanged saved level after the build, set the pack folder again, clear the static flag and execute `calder_services.py`. It binds gameplay on a second `_Services` duplicate without a second geometry import. The regular import already places an inactive host. Keep **one** host. Review the fitted level, set **District Enabled** on the new host in this copy only, save the duplicate and use the existing game mode and hero. Consume `atlas_cm.json` in the private atlas for final road display. Preserve all import receipts privately.

Rollback keeps the old launcher, donor, profile and source. Omit the Calderwick folder, its two dispatch edits and any optional exposure call together. A failed import gets a fresh revision. Do not reuse partly generated packages or publish private dependencies.

## 5. Join the existing minimap and expanded map

Follow Dot’s [shared cartography workflow in #104](https://github.com/liamjfx-source/elastic-band-man-2/pull/104) on the exact final candidate. No second HUD. Do this after saving the host activation state, including any `_Services` duplicate. Reload the saved map outside PIE, set `EBM_CALDERWICK_PACK` as in step 4 and run `record_editor.py`. The reader compares civic pins, tagged meshes, transforms, rig, donor, data and package lineage. It writes `placed_C01_R01.json` and a separate unsigned `review_C01_R01.json`. Set `EBM_CALDERWICK_RECORD` to R02 or later for a new placement. Keep earlier records.

On the reviewed copy Dot records the surveyor’s name and the native findings in that review. Mark `meridian_retained` after confirming the earlier district or its reserved site remains clear. Leave `services_verified` false until the host is enabled and actual bus transfers have been checked. Do not substitute a hash from an earlier disabled map.

```powershell
$Level = (Get-Content -Raw "$Work\placed_C01_R01.json" | ConvertFrom-Json).new_map
$File = Join-Path "$Donor\Content" ($Level.Substring(6) + '.umap')
py -3.12 Tools/Calderwick/shared_index.py "$Work\pack_C01" "$Work\placed_C01_R01.json" "$Work\review_C01_R01.json" $File "$Work\index_C01_R01"
```

Use the emitted `EBMCalderwickMapIndex.inl` with the existing `Entries`, `Ribbon` and `Pin` declarations in the private `EBMCityCartography.cpp`. Invoke `CalderwickIndex(W)` beside `MeridianIndex(W)` and `ZermattIndex(W)`. Regenerate Meridian’s package gate and placement receipt for this same combined level. Preserve its exact identity checks. Exclude generated `EBM_CALDERWICK_WORLD` mesh batches from generic box discovery while retaining normal landmark actor discovery.

The shared JSON gives the actual curved outline, park and basin polygons, both edges of the approach, 39 roads including the extension, public-entry flags, doors and 1,277 oriented plots in world centimetres. Extend the existing bounds using the union of regions and approaches. Shade polygon coverage only. Keep the original world and both other regions visible. The crater label comes from its physical rim gauge. The map skips duplicate civic pins, underground spoilers and unverified service stops. Map data grants no fast-travel surface. Rebuild and inspect both map scales on the final candidate before release. Save revisions invalidate the placement receipt.
