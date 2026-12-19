# V2-010A | Private art intake for the first native build

## Inventory at handoff

| Item | Verified from V2 source | Still to verify privately |
|---|---|---|
| Original Elastic Band Man rig | Build recognises one UE5 mannequin FBX; the original ZIP has a byte count and SHA-256 pin in `Design/release-assets.json`. | The source ZIP itself was not available for this audit. Confirm provenance, mesh weights, bands, skeleton, textures, and rights. |
| Walk and run | Build and Editor setup require individually named FBXs and check imported clips against the imported mesh skeleton. | Archive presence, clip quality, loop seam and speed; native import not run. |
| Idle, jump, ledge hang, band-ping attack | Not wired in the current Editor setup or named in its acceptance marker. The contract has proposed aliases and destinations, not confirmed files. | All four are **unverified in the master**, not confirmed absent. Confirm clips privately; distinguish jump start/air/land and compare hand contact on hang. |
| Woodland scenery | The visual preview uses Engine shapes and solid material fallbacks. Oak, pine, tent, brick and wood destinations match 013D's proposed paths. | No released replacement meshes/maps with verified provenance were found for this task. Keep fallbacks until each private intake is approved and checked. |

The pin verifies bytes, not commercial or public redistribution rights. A passed local report never authorises a public upload. Keep archives, native assets, artist records and any private report outside the public checkout. No change to the existing import, runtime or Woodland generator.

## Repeatable checks

Run with Python 3.11+ from the repo root:

```sh
python -m unittest discover -s Design/Art
python Design/Art/audit_intake.py --archive <private-character-archive.zip>
python Design/Art/audit_intake.py --records <private-native-observations.json>
```

The archive pass checks the pinned bytes and identifies unique suffix matches case-insensitively without extracting. It reports logical IDs and statuses, not member names or paths. Exit 1 means the baseline rig/walk/run naming gate or provided record gate failed; exit 2 means invalid input. Optional clip states do not change the current build gate. Running without inputs reports `not_checked`, never native acceptance. A single matching FBX is only a candidate. Alias changes are separate from the current import script.

For the optional post-import pass, provide a local JSON object named `assets` containing one record per logical ID from `intake_contract.json`. Supply actual observations, not defaults:

- Every record: `asset_path` (long package path), `sha256` (source file), `creator`, `licence_ref`, `approved_for_private_build` and `public_redistribution` (`withhold` or `approved`). The tool only checks record completeness and consistency, not the licence itself.
- Rig and clips: identical full Unreal `skeleton` object path. Clips also need `sampled_frames` and `preview_reviewed`; inspect the pose, not just a sample count.
- Rig, tent and trees: `lod_triangles` in LOD order, `material_slots`, and a `pbr` map with `base_color`, `normal` and `orm`, each with `srgb` and `max_side_px`. Base colour is sRGB, normal and masks are linear. Document deliberate neutral roughness or AO overrides separately rather than calling missing maps imported. Installed brick and wood base-colour slots have top-level `srgb` and `max_side_px`.
- Unrecorded slots are reported as `not_checked`; no package or map is opened, created or edited.

## Native intake sequence (V2-010 or later)

1. Copy the approved ZIP to restricted storage, leave the master read-only, verify the pin, then import only the selected FBXs into a clean Unreal checkout. Use one mesh and one target skeleton; do not overwrite or silently retarget a different skeleton. Check reference pose, hierarchy, centimetre dimensions and orientation. Epic documents the [FBX skeletal mesh pipeline](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-skeletal-mesh-pipeline-in-unreal-engine) and [animation import](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-animation-pipeline-in-unreal-engine).
2. Import the clips as animation-only on that skeleton. In Unreal, step through idle, jump transitions, hand-to-ledge lock and band release timing. Compare with the approved hero appearance. Do not fall back to the obsolete character during a missing animation.
3. Review actual diffuse, normal and packed mask bindings; use R/G/B for AO/roughness/metallic if the source is labelled ORM. Check normal-map compression and silhouette at each LOD. The budgets in the contract are proposals for the first slice, not on-device measurements.
4. For scenery, fit the approved pivot and scale to the existing guard, trail and doorway clearance. Preserve authored collision and stable gameplay anchors instead of swapping collision to the decorative asset. Review in the versioned Woodland map and test Windows and mobile separately before accepting performance.

Keep native screenshots, package results and unresolved rights in the private development register. No native assets or playable build are delivered by this task.
