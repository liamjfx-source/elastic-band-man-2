# EB2: dimensional shop signs
Owner-approved visual direction 2026-12-24. Twelve individually styled shop and
commercial venue signs based on native map cartography names and the earlier
shop-front survey. Signage concepts are visual references, not existing gameplay.
The original sign artwork and meshes are project-created, no official commercial
logos, third-party meshes, private map assets or font binaries are included.

## Assets and transfer
- `catalog.json`: exact display names, known survey anchors, material colours,
  sign styles, emissive intensity, intended mounting method and starting dimensions.
  Width/height are concept metres and **must be fitted** to real measured frontages.
- `build_signs.py`: Blender 4.3 geometry authoring using local OFL and DejaVu fonts.
  `Ready/*.glb` and `Ready/*.fbx` are original rigid meshes, separate material
  slots for housing, rim, typography and icons. Rear mounting plane is local Y=0;
  X width, Z height, face -Y in Blender. Verify actual Unreal import axis.
- `render_signs.py`: reimports the real GLB meshes and renders the board.
- `ue_import_survey.py`: Unreal Editor, isolated copied map only; set
  EBM_SIGN_STAGE, EBM_SIGN_MAP, EBM_SIGN_MODE (survey/import).
  Outputs complete sign inventory and site candidates. Floor anchors are ONLY
  survey origins, never mounting transforms.
- `ue_place.py`: requires a hand-authored MeasuredPlacements.json after verified
  support measurements, mesh fit and headroom. No guesses from name or floors;
  preflights every entry; only retires original TextRender signs. A hanging
  sign requires measured bracket proof. Add measured local spill lights with
  bounded intensity and range; preserve the world clock and existing circuits.

## Required native checks
Keep old game and prior maps untouched. Match real frontage scale and lettering
orientation, preserve 2.3 m walking headroom, doors, windows, collision and player
traversal, confirm no floating signs and no duplicate labels. Check night/dusk
and midday at player height. Emissive face must not substitute for actual light
on the entrance. Verify shadow-free short-range spill and existing switch/
opening-hour behavior; use local sign materials, never globally brighten world.
Do not blanket-add bright lights to every sign without profiling.
Test desktop and reduced quality tiers; do not claim phone performance untested.

Current status: **geometry generation and independent Blender GLB reimport;
Unreal import, fit, light-state wiring and native placement pending.** The
current playable map is unchanged. Source and originals may be committed; no
licensed Fab content or private character/world assets are included.
