# Snowline S01 · V2-010F

[Original geometry](../../Tools/Snowline/collection.py) · [Editable assembly](../../Tools/Snowline/Assembly/Snowline.obj) · [Wavefront materials](../../Tools/Snowline/Assembly/Snowline.mtl)

The previous boots used cubes for toe and catch and a cylinder at each calf. This artwork uses the same two sets of six components. It does not change the driver, ski animation, binding timing, hero body, fit, hidden seat or kit inventory. The left ski is blue, the right vermilion. Both have a two-peak emblem. The blade, boot and pole shapes are original.

## In the isolated native copy

1. Start from the approved #115 and #121 connected candidate, including any later #135 powers changes. Keep the current 47-bone mesh, 15 original clips and 26 ski clips. Never rerun the hero or motion importer for this artwork.
2. Copy the Snowline source directory beside SkiMotion. Apply Tools/Snowline/after_115.patch to the connected EBMAlpineSkiGear.inl. It adds an include and changes only how CreateVisuals selects the six mesh assets per side. Keep the UEBMSnowBoard class for the first blade and the original callbacks. Retain the existing fallback assets privately. The patch’s fallback references come from the public host source. This package contains no commercial files.
3. Place the exact #104 Tools/Meridian/forms.py beside Tools/Snowline under the shared Tools parent. Only this geometry helper is needed. Its blob is checked. No city or imported city materials are needed. With the Geometry Script, Python editor and editor scripting tools available and PIE stopped, execute Tools/Snowline/create_editor.py in the isolated editor. The script refuses an existing S01 directory. Preserve partial attempts and begin in a clean duplicate. It writes twelve original static meshes and one vertex-colour material under `/Game/Generated/Snowline/S01`. Include that folder in the cook.
4. Add `-EBMSnowline` alongside the working `-EBMCoilSkiMotion` arguments on the duplicate only. Missing or mismatched models or material use the original complete kit. No individual piece is silently mixed. The message `EBM_SNOWLINE S01 mounted on 12 original components` means assignment only. Native visibility, open/close, boot clearances, basket clearance, carried posture, downhill feel and performance remain with Dot. Roll back by relaunching without the added switch. Keep any accepted older previews and saves.

## Axes

| Part | Source origin and reference dimensions |
| --- | --- |
| Ski | Tail at zero. X across, Y up, Z along the 165 cm blade. The original 0.95 length factor and 77 cm mount offset remain. |
| Binding | Deck plus 4 cm. The heel release, spring rails, stop arms and toe cups travel as one. |
| Shell | Boot plus 4 cm forward. Rubber, wear bars, toe guard and twin instep straps. |
| Cuff | Boot minus 6 cm forward and plus 10 cm up. Open padded shaft, pull tab and ankle hinges. |
| Buckle | Original animated front pivot. The gold arm moves with the latch. |
| Pole | Centred on Z, tip at -50 and cap at 50 before the host scales to the measured shaft. Two staggered baskets. |

The DCC assembly is in metres, Z up, +X forward, +Y left. Keep its MTL alongside the OBJ. The twelve editable objects are arranged at rest. For runtime use the script which preserves separate pivots, precompensates the existing component scales and uses finish masks. To re-export the assembly to an empty path, use `python -B Tools/Snowline/interchange.py PATH_TO_104 NEW_DIRECTORY`. No native import, fitting, test, capture or live action was performed by Astra.
