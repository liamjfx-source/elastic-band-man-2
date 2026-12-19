# V2-013D | Woodland visual preview

This is source for a separate Unreal Editor preview, not a playable map or finished art pack. Starting a native game, loot, crafting, recovery, and combat binding remain with gameplay integration. No files from the prototype, 013C, or V1 are modified.

## Generate in Unreal

1. Open the V2 project with Python Editor Script Plugin and Editor Scripting Utilities enabled (already set in the project). Save or close dirty maps and stop PIE.
2. Use **File → Execute Python Script** on `Content/Python/generate_woodland_013d.py`.
3. Open the map named in the Output Log in **Lit** mode. The script creates a separate `/Game/Generated/WoodlandVisuals/Visual_<digest>` map and a versioned palette folder beneath it in the Content Browser. It will refuse to overwrite either. If generation is interrupted, inspect the log and use a clean checkout or manually remove **only** the failed generated preview and its palette, not the original Woodland map. Generated packages are review artifacts, not committed source.
4. Inspect the tent-to-bench route and the street from both running and shoulder-height cameras, check the bridge rail and ramp joins and confirm F111 is a town hospital. Verify that all 75 base actors retain the 013C IDs/transforms/collision profiles, the preview does not spawn the old prototype, and shop and hospital entry are unobstructed. Compare masked signage, corridor visibility and prop clipping on Windows first; verify native Android/iOS lighting and FPS before accepting them. This source uses a preview game mode, not shipped gameplay.

The generation includes an A-frame canvas tent, a wide-bay sawmill, an outdoor vice/bench, shop shelving and service counter, three attached terraces with different doors and projecting bays, and an F111 town hospital frontage with a canopy, reception desk, and waiting bench. Upper façades and the terrace homes are visual shells, not traversable interiors. The starter walking surface and bridge guard widths are carried over unchanged; trees and marks are decoration only. These Engine meshes and solid preview materials are placeholders, not the final realistic assets, textures or water shader.

## Art intake and limits

- Native daylight is one shadow-casting sun, one non-realtime skylight, and sky atmosphere. Solid sRGB-authored swatches become simple opaque lit materials; the river is a non-colliding opaque proxy. No Lumen, Nanite, layered translucency or project rendering settings are required by the script. Actual skylight and atmosphere behavior must be checked on the native renderer used to ship.
- `visuals.py` is the placement manifest and contains explicit stock Engine asset paths and proposed private import paths. Tree fallbacks are cones/spheres and cylinders; buildings use modular boxes. The private paths are never loaded by this generator.
- Before replacing a fallback, verify asset creator, licence, intended commercial distribution and redistribution permissions, source and textures. Keep private originals out of this public repo. Review pivots, measured width/height, material slots, silhouette, and test the replacement independently in the versioned preview. Preserve existing colliders: decoration stays `NoCollision`; architectural blockers are simple boxes. Never import complex mesh collision to replace a physical route or recovery marker.
- Native first-slice budgets: 190 decorative mesh placements (not counting the 75 base actors), 120 decorative cubes, 44 vegetation placements, 8 signs, 24 simple materials and one shadowed light. Tree cull target 75 m, clearing props 45 m and signs 36 m. For production art, target ≤2 material slots on props/trees; tree mesh ceilings 4k / 1.5k / 400 triangles across LOD0/1/2, merge repeated meshes into instances after verifying transforms and culling, and prefer 512–1,024 px shared opaque texture atlases on mobile. These are targets, not measured draw calls or device frame rates. Windows first; check 30 FPS lower-spec and 60 FPS capable mobile only after packaging and on-device profiling.

## Offline checks

```sh
python -m unittest discover -s Design/Woodland
python -m unittest discover -s Design/Woodland/Generator
python -m unittest discover -s Design/Woodland/Visuals
```

These cover placement determinism and bounds, protected approach/marker clearance, fallback budget, preserved base placement and protected IDs, doorway dimensions, and three mocked editor guards. They do not prove native Editor API execution, rendering, collision or playability.

API references: [UE 5.5 material editing](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary?application_version=5.5), [static mesh bounds](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StaticMesh?application_version=5.5), and [sky light](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkyLightComponent?application_version=5.5).
