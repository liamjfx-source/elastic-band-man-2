# Astra storefront integration — 22 December 2026

- Baseline: PR #33 (4958fb0), verified local Unified Atlas build. Pulled PR #34 at 1acbd80; merged its 43 additive files on a successor branch. No edits to main, V1, or prior playable map.
- Corrected Windows autocrlf conversion for byte-verified glTF files. All three catalogues now decode and hash-verify: 31 meshes, 173,422 triangles in total. Six portable fittings tests pass.
- `pack_native.py` embeds the original PBR maps and isolates every mesh; pivots are maintained and orientation is transformed for UE. `survey_native.py` inventories existing level actors and measured Larch Bakery / Riverside Coffee dimensions.
- `apply_native.py` is the native integration candidate. It duplicates the map; tests measured floor support, fit, collision and ten standing capsule paths; preserves existing signs, interaction logic, and terrain. Native acceptance requires receipt, visual/gameplay evidence and separate launcher. No private maps or restricted Fab assets published.
- PR #27–29 remain separate, not integrated in this storefront pass. 
