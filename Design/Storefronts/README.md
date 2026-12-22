# V2-021A · High street shop art

This is an additive art pass for existing shops. The source branch starts at
`a2d925da8b33662b528b8771c3397b3530a1fad9`. Keep the private level, existing
collision, entrances, shutters, signs, lights, interaction markers and controls.
The Game Plan sections 1, 2, 7, 10, 11, 11A and 13 cover this work. Shelf labels
are scenery and set no prices or transactions in the economy.

## Fittings

Open [Fittings.gltf](../../Art/Storefronts/Ready/Fittings.gltf) together with its
sibling binary and three images. The five meshes each have one material slot.
Positions are in metres, Y up, origin on the bottom plane. The node offsets
exist for inspection. Use mesh vertices when placing individual props.

| Prop | Source | Adaptation |
| --- | --- | --- |
| PineCubby | [Wooden Display Shelves 01](https://polyhaven.com/a/wooden_display_shelves_01), James Ray Cock | Reorient to face customer, join three drawers, floor pivot |
| MarketRack | [Steel Frame Shelves 01](https://polyhaven.com/a/steel_frame_shelves_01), James Ray Cock | Correct source scale by 0.1 to 214 cm, measure five boards |
| BakeBoard and MarketBoard | [Standing Chalkboard 01](https://polyhaven.com/a/standing_chalkboard_01), ParzivalCG | Reduce to 106 cm, remap slanted faces to original illustrations on both sides |
| CarrotCake | [Carrot Cake](https://polyhaven.com/a/carrot_cake), Greg Zaal and James Ray Cock | Preserve physical size, reseat origin, re-atlas |

These four [CC0 assets](https://polyhaven.com/license) are redistributable.
The project supplies original shop artwork. Text is rasterised from DejaVu,
with no font files bundled. No Fab, personal data or private map bytes are
included. [sources.json](../../Art/Storefronts/sources.json) pins 23 upstream
files, 8,048,584 bytes, including the authors, URLs, publisher MD5 and local
SHA-256 digests. [Fittings.json](../../Art/Storefronts/Ready/Fittings.json)
identifies the derived files, dimensions and mesh counts. The shared 2048²
atlases use sRGB colour, linear AO / roughness / metalness and an OpenGL
normal map. In Unreal invert the normal green channel at import.

## Rebuild and inspect

Run from the checkout. The files in `Ready` can be consumed offline.
Rebuilding the fittings used Python 3.12, NumPy 2.3.5, Pillow 13.0.0 and
DejaVu fonts. On Windows point `EBM_FONTS` to a DejaVu TTF directory.
Download to an external cache only when rebuilding.

```sh
python Art/Storefronts/sources.py ../StoreCC0 --download
python Art/Storefronts/fixtures.py ../StoreCC0
python Tools/Storefronts/geometry.py
python Tests/Storefronts/test_fittings.py -v
```

The decoder verifies the SHA-256 receipts before conversion to Unreal
centimetres. The artwork was imported and inspected in Blender 4.3.2.
Native visual acceptance, collision, mobile profiling and store visits
need the actual UE 5.9 build. No main merge, private level edits or changes
to player shortcuts. Roll back by retaining the prior map and omitting this branch.
