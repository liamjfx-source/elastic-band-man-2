# Recovering the expanded Windows world

## Scope on 22 December 2026

Public baseline [PR #13](https://github.com/liamjfx-source/elastic-band-man-2/pull/13) at `a2d925da8b33662b528b8771c3397b3530a1fad9` has 53 files. It contains a native module, an Editor target fix, development generators and a character archive pin. There is no committed playable map, skeletal mesh or animation package at this commit. The five portable gameplay programs and 73 Python tests pass on this baseline. An Editor build was reported on Windows for the compile fixes. This audit has no independent Windows build or packaged game evidence.

Preserve the expanded project, its existing shortcuts and all rollback copies. Work from a **separate, rights-reviewed copy** for testing. A fresh run of the original Woodland setup would recreate an older prototype. Never run it against the current world to resolve a missing file. Keep the map and code selected by the current launcher together.

## Reconciliation inventory

The private column summarises the native team's reports. No private file has been fingerprinted in the cloud. All rows require actual file comparison. A successful test on one child map does not establish that a different child contains the changes.

| Scope | Reported private work and evidence to recover | Public coverage and next check |
| --- | --- | --- |
| Active world | Current project copy, `Saved/RivercrestResortReceipt.json`, launcher, selected map and game module, related verification and generation scripts | Confirm actual long package name against the launcher, receipt, file hash and any external actor packages. Capture changes outside Git. Do not infer ancestry from a shortcut name. |
| Original hero | Private 150k rig, walk/run, materials, camera exposure, tiny-mesh scaling, separate high detail weight transfer | #14 has scale/exposure and import fixes. Recover later lighting changes including local `75a7965` if present. Archive pin in `Design/release-assets.json`. Preserve the 1,011,256-triangle master and private preview separately. |
| Stretch and controls | Charge/landing, 9.3 cm reported shop landing, grip/drop/mantle, glancing roof support, left drag, zoom, settings, three touch actions and joystick | #11 predates the roof and input pilot. The seven-track `/Game/Characters/EBM/StretchPreview/AN_EBM_Stretch_Prototype` is a private clip, 39 samples at 30 Hz. Check actual playback during gameplay, collision and release separately. |
| Starter adventure | Resource visuals, tent to bench, enemy and hospital fixtures, inventory and rewards | Main has basic transactions. #10 proposes local saves. Retest equipped axe, skill benefits, actual damage and healing, securing loot, death, reload and the uninterrupted route. |
| Woodland | Ground cover, joined trails and later supply-guide removal, bridge and water, roof collision, glazing, campsites, original foliage, trees and rocks | #12 is an earlier isolated art candidate. Preserve the roof correction, ground collision, marker identifiers and active bank material. Check ridge seam and tree contacts. |
| Old Terrace and F111 | Stocked shops, shutters, walking staff and visitors, wards, labs, treatment bay, lift, switches, ceilings, TVs and vending | Recover utilities, tags and input scripts with each matching map. Check both lift directions and switch groups. Validate fire pin, discharge, extinguish and shutter motion separately. |
| North and east | Northern Reach, East Reaches, alpine village, snow and tracks, Meridian, Copper Dunes, Cedar Lantern and Stonewatch | Identify actual terrain, collision meshes, lights, decals, doors, dressed buildings, height grids and road data. Check previous seam repairs and failed gateway placement before use. |
| Atlas | Shared roads/terrain/footprint index, compact rotating map, world relief, normal click opens map, developer travel separately gated | The latest proposed artwork and search are design work. Recover actual indexed sources first. Check rotation, entrances, key and zero ground-click movement. |
| South Link and services | Road, crossing, verge and embankment, forecourt grade and terrain tie, pickup fuel/boarding/driver camera | Recover drive-out fix, wheel support, stationary refill and safe exit. Verify approach and exposure in actual play. Prior driveway and gateway probes include failed candidates. |
| Activities | Three golf holes, MX circuit, High Ridge ski hire/equipment, Village Express and piste, peaks and quarry, Rivercrest coaster and 20 reported slide routes | Capture actual code, route data, receipt and map identity for each. Verify rental, rides, exit, ski timing and scoring in play. Static displays and startup tests do not establish playable activities. |
| Hostile City | Separate freight pilot, continuous-world freight quarter, private six-enemy encounter and level 5 Warden | #15 and #16 describe an older isolated generator. Its fixed joins are retired. Folder-based deletion in #16 needs explicit actor ownership before any rerun. Check enemy reward and full boss playthrough. |
| Friendly Downtown | South Link junction, six fronts, entrances, furnished shops, moving pedestrian routes, lit signage and later street-detail copy | Compare later street pass with selected map without overwriting either. Verify the player-height crossing to shop and rooftop, pedestrian collision and lighting. |
| Other candidates | Salvage yard, shared fire utility fix, wildlife and companion investigations | Preserve separately. A staged dependency or design idea is insufficient evidence of native gameplay. |

## Open branch snapshot

| PR | Commit | Use in recovery |
| --- | --- | --- |
| #2 | `ef4e5e15209f6b1cdbbc47d98c10ccb1e031cc0a` | Earlier layout already integrated via #3, superseded by later data |
| #10 | `2e6ce1c810e981eaa92d9ef127aade8349b32ccb` | Save candidate, shared controller changes |
| #11 | `eb5eb28a4ca0c49f2c99f42f99f086ceabcd91d3` | Dynamics, shared pawn changes |
| #12 | `22d1be1a8ce05dff4fd18e7702a415a40fb41653` | Isolated visual and intake tools |
| #14 | `c5f85c2c68b78d4e2e6670038801d043ea45e81f` | Import, pawn scale and exposure |
| #15 | `c6af92c16a3d44be2258e5865a7eeac927043cb4` | Isolated freight blockout |
| #16 | `1818f568ea202cfaf516516cb4070cd3c9b2c726` | Art pass stacked on #15 |
| #17 | `8eec94ae800ddc4eae9b2e7708cefb9038de533a` | Publication instructions |
| #18 | `e31264f343ad138b95280d9f63d03a808218f850` | Contribution and current world rules |

## Private dependencies and promotion

1. Preserve a versioned, access-controlled backup of the native project, external scripts, asset receipts and previous working launchers on authorised storage. Verify restored files by SHA-256. Keep raw vendor packs, originals, unrelated personal files, saved logs and derived caches out of the public tree.
2. Record stable project-relative paths, byte counts and SHA-256 per package, generators, creator, applicable licence and approved acquisition method. Include sidecars, World Partition external actors and objects, material parents, skeleton, physics and animation assets. Use the existing archive pin and `Design/Art/intake_contract.json` for the starter rig. Never infer rights from an installed file.
3. Separate approved original source, generated data, third-party code and private binaries. Submit only reviewed redistributable changes from a clean branch. Keep private retrieval instructions in authorised storage. Public manifests should identify opaque receipt versions, reviewed asset identifiers, hashes and reproducible import steps without exposing private URLs or machine paths.
4. Compare content against the selected map in the UE Asset Audit and Reference Viewer including soft references. Check that map, modules, launcher arguments, package versions and gameplay bindings match before enabling the test. Build and run a copy on the exclusive Windows host. Log fixture results separately from a full manual starter route, packaged build, player-height captures and frame-time data.
5. Roll back by selecting the preserved launcher and matching project copy. Never take a missing local path as permission to delete a file. Do not promote a conflicting branch or claim a fully recovered world without signed-off rights, exact receipts and native retests.

## Read-only inventory tool

Use Python 3.11+ and Git with the pinned #13 commit available in a separate public clone. The native project may be a non-Git copy. Run against a stable, saved copy. The tool neither starts Unreal nor saves or closes a window. It does not include unsaved memory, scripts outside the project, or an automatic backup of content. Allow time to read every project package. Use a new output path on a private drive with restricted permissions.

From the public clone on Windows, with `$project` set to that private project directory and `$private` to a private directory **outside both trees**, run:

```powershell
py -3.11 Tools/Reconcile/inventory.py --project $project --output "$private\inventory-01"
```

Inspect `inventory.private.json`. Compare `receipt_maps_on_disk` to the launcher and the active game log privately. Set `$level` to the exact long package name from the confirmed launcher. Repeat with a new output path:

```powershell
py -3.11 Tools/Reconcile/inventory.py --project $project --level $level --output "$private\inventory-02" --snapshot-source
```

* `--level` requires a matching Content map and an explicit package reference in `Saved/RivercrestResortReceipt.json`. A reference alone does not prove the map is active. The tool checks a sibling map hash where present, such as `map_sha256` beside `map`. When `receipt_pin_verified` is false, independently match the selected package digest with a trusted backup. Unknown receipt formats require private inspection. Never edit a receipt to pass this check.
* The tool reports relative names, sizes, SHA-256, additions, modifications, line-ending differences and missing baseline files. A missing path is a review item. Reparse points, links, unresolved LFS pointers, concurrent file changes, invalid projects and occupied output folders stop the run. Treat an error or an incomplete output as unusable. An inventory cannot detect broken Unreal package internals or establish a complete dependency graph.
* `--snapshot-source` copies only changed code candidates into a private review folder, skipping binary, unrecognised, third-party plugin, oversized and potentially sensitive text. Config, maps, raw assets and the receipt are never copied. This filter cannot infer a licence or detect every secret. **Do not publish the report or bulk-stage the review folder.** Inspect each diff and select cleared material manually. Only code in the project root, Source, Shaders, Content/Python, Scripts, Tools or Tests is eligible. Check separately for external build scripts and standalone launchers.
* Tests use synthetic fixtures. Run `python -B -m unittest discover -s Tests -p test_reconcile.py -v`. Verify the public checkout by pointing `--project` at the repository without a level and checking for 53 baseline matches unless other changes are present.
