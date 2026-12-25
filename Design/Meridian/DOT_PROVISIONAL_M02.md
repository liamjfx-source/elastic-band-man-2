# M02 portable geometry staging — 25 Dec 2026

Status: **PROVISIONAL GEOMETRY ONLY; no release; native import QA pending.** Native editor and standalone/runtime survey of copied combined world recorded zero physical city overlaps (one engine debugger object's effectively unbounded box excluded), no Zermatt overlap, and 20/67 centreline Pawn traces on actual EastTerrain_00_00. The remaining 47 lie beyond the current terrain. The MeridianRoad visual static mesh uses NoCollision, so separate native GeometryScript world-space triangle observations are used for visual fitting, not substituted for physical collision. Raw receipts remain private.

- Request SHA256: 93f4dd84e07203dba854ee3834dfd92dcd4492554f23bf148d8267a33622002b
- Original editor survey SHA256: 7ba672202763a1dd339fc722d06c13d4671681fff46512bb860034851d9d16f9
- Native Pawn survey SHA256: 457b286c43a9552f82b7f8b5efaaa4304ffd50c3e6d589ef2bcba4156ec05e59
- Native 306-triangle road visual receipt SHA256: 062ee0eaa46dd2f96d55b719b38be7ce90350faf711a3a8e16e2a01764b4aa94
- Supplemental survey SHA256: 823c0b4f9789a3b9050bb27e5843baea1a5759ab8a901bd74b6b9f4efe8973a7
- Preliminary site fit SHA256: 62fff689f458b1563784c4d7e6abee8b83b73c1ef4f2324c0f9d6a803eb33ff6
- Pack manifest SHA256: 9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b
- Private geometry package SHA256: e09511547f8d294ab8a67a0ebff253d3734f8aab79ea1d37aa00abdab7a5b688

Actual first terrain centre Z=8.82923544m. Actual visible road top centre=8.91908382m, right lane=8.95829999m; no visual triangle at left lane. 483.8287 m engineered preview smoothstep descends to the existing local city datum with maximum 2.7648% centreline grade. All subsequent measured lane elevations lie below the new road profile; first section is banked to match the available visual triangles. The new fill beyond measured terrain is explicitly engineered, not described as surveyed terrain. Continuous collision-backed side/underside geometry and city apron bottom at -2m avoid unsupported paper-thin surfaces. No current-world terrain is deleted.

257 valid compressed mesh chunks, 542,205 triangles, SHA and face count verified. City geometry retained from compact initial bake; approach regenerated against updated measured visual seam profile using identical source pack format. All other city chunks unchanged. `provisional_geometry_preview.patch` records the surgical source modifications. Keep existing private map-name path and installer long-path corrections. Use `EBM_MERIDIAN_STATIC=1`; the preview flag must prevent service binding/release. The current corridor approval remains **false**, because physical drive/walk transition is still unverified. No native rendering/frame rate/collision acceptance is implied; no production placement or deployment.

Shared minimap/atlas adapter now allows provisional geometry only when exact placed map/import/manifest hashes and separate runtime geometry verification are recorded, with all original Zermatt checks. No guessed teleport, no service activation, no future promise. Eight portable tests passed, including the explicit provisional gate and actual C++ index line endings.
