# V2-010C · Four hero studies

Game Plan chapters 01, 02, 10, 11 and 13. Isolated procedural design review for the player and family. The four options use the same character identity and a shared six-palette contract. No UE module, project defaults, gameplay maps, live model or save files change.

## Reproduce privately

Use Blender Python (tested with bpy 5.3.1 on Python 3.13), NumPy and Pillow. Run the scripts from a new **private output directory outside the checkout**. They create or replace files in that directory. Use separate Python processes, never an open Blender session. For the comparison only, supply the approved private rig GLB as the argument to studio.py. Windows presentation lettering uses Segoe UI.

1. Run python -B <tools>/studio.py <approved-rig.glb> for the existing model in its rest pose.
2. With SAMPLES=12, run python -B <tools>/hero.py 1 and repeat for 2, 3 and 4. Use Classic throughout. A trailing quick argument produces only small test renders. Launch each in a separate process.
3. Run python -B <tools>/articulate.py. The final choice-1.blend through choice-4.blend add coordinated wrap and lip keys to the initial design files. Use these for review.
4. Run python -B <tools>/proof.py with SAMPLES=3. It reloads all four, verifies finite geometry and nonzero key displacement, records mesh-checks.json and renders a 24-frame turn and lip study. Faces smile, purse and widen. The rotation is for inspection.
5. Run python -B <tools>/colours.py with SAMPLES=7, then python -B <tools>/boards.py. The first illustrates Classic, Candy, Ocean, Galaxy, Sunset and Forest with one reference head. Lips stay red. The other writes four paired full-body and face views plus the rest-pose comparison. Use PALETTE with hero.py for an alternative colourway in a separate folder.
6. Run python -B <tools>/verify.py to check hashes, board outputs, animation and cavity images. Inspect every key expression separately.

## Review limits

These are interwoven ribbon studies with a recessed sleeve, dark interior, shaped red folds and coordinated face keys. They have intersecting bands and open hidden ends. They are not manifold printable objects or game-ready topology. The depth figure measures mesh extent on the local Y axis from the foremost lip to the rear of the sleeve. It does not measure a collision volume. The neutral reference is rendered from the supplied rig, which is never bundled.

After one silhouette is approved, retopologize, bind, implement full closure and stretch controls, generate LODs, validate UVs and confirm palette selection in new and existing saves. Validate idle, walk, run, jump, fall, land, roof grab, hang, climb, stretch, grapple, release and seated poses on the accepted skeleton inside UE 5.9. No acceptance of those features follows from the face study.
