# Hero quality review — private visual candidate

Owner request: improve the original character's visual appearance. Preserve the approved face, silhouette, proportions, eye-less black mouth, vivid rubber bands, and existing working Unreal build. No map or gameplay changes. This is a Blender visual/skin transfer candidate, not a native gameplay release.

## Inputs (private, do not redistribute)

- Tanglewraith_Master_1011256.glb (97,167,596 bytes; SHA-256 1f0b0f7c617ccc0498364d53f7f14a3314ba8c862b4756c636fdc0766836ae6f). Original UVs and 1,011,256 triangles.
- Original Meshy walking rig FBX (117,977,724 bytes; SHA-256 68b1c59d03b1ce1d600dccd74092de5c770e9e8b00ae685d19b75f568da6ba5e). 150,000 triangles, original skeleton and motion.
- Place the two input files in a private workspace; copy these scripts into a child directory `hero-review/`. The generated texture must remain alongside the render scripts. The Blender files and textures belong in private owner storage, not this repository.

## Reproduce

Using Blender 4.3.2, Python, Pillow and NumPy, from the private workspace:

```
python hero-review/regrade_texture.py Tanglewraith_Master_1011256.glb hero-review/Hero_Rubber_BaseColor_8K.jpg
blender -b -t 8 --python hero-review/render_hero.py
python hero-review/compose_comparison.py
python hero-review/regrade_clean_rubber.py Tanglewraith_Master_1011256.glb hero-review/Hero_Clean_Rubber_8K.jpg
blender -b -t 8 --python hero-review/render_clean_variant.py
python hero-review/regrade_clean_rubber_v2.py Tanglewraith_Master_1011256.glb hero-review/Hero_Clean_Rubber_V2_8K.jpg
blender -b -t 8 --python hero-review/refine_v2_render.py
```

The review compares the actual original 150k rig and the authentic master in the existing walk animation. Source master is preserved byte-for-byte, UVs and geometry are retained. A physically dielectric satin rubber material replaces excess metal reflectance. The first palette is a conservative colour pass; the second is a stronger clean-rubber study, with dark albedo-dependent roughness/specular to preserve a black mouth; final refinement uses stable RGB mixing to suppress speckled neutral-band hue artifacts. 8K authored texture retained; packed review Blender projects use 4K copies for preview memory.

536,105 original master vertices were assigned weights by nearest surface interpolation from the original rig, zero missing weights, zero sums outside 0.8–1.2 before normalisation. The 1.9m rest scaling matches the original rig; the evaluated walking-frame bounds matched within 5mm. A single pose and studio render are not full-motion deformation/performance proof. No direct live mesh swap, animation retarget, temporary map replacement or main merge. Before promotion select preferred appearance, import the exact approved texture onto the private existing high-detail rig (or derive suitable LODs), independently validate compressed clips and actual stretch, compare normal gameplay and frame time, preserve fallback. Check mobile budget separately. All private renders/outputs are saved separately with owner access and hashes tracked.

Cycles build lacks OIDN support; successful reviews were rendered without denoising. Do not use this studio imagery as gameplay footage.
