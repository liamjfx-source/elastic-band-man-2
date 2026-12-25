# Meridian Spires | P01 visual handoff

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source for a separate native candidate, subject to Dot's acceptance. M02 remains provisional. Leave all transport, traffic, taxis, compass, vending and shop services off.

## Fast path from Dot's reconciled U01

Use a **fresh copy of the U01 authoring tree** with Cloud Walk checks, `EBM_CLOUD_WALK` tags and the Night Glass installer already reconciled. Keep U01's pack separate. From the copied source root apply only `P01.patch` from this PR and copy #173's `Tools/PulseStops/pulse_columns.py` beside `bake.py`. The U01 installer needs **zero edits**. Skip #173's original patches, shelf and all C++.

~~~powershell
git apply --no-index --whitespace=nowarn "$Dress/P01.patch"
Copy-Item "$Pulse/Tools/PulseStops/pulse_columns.py" Tools/MeridianFuture/
py -3.12 Tools/MeridianFuture/bake.py "$M02" "$Original/manifest.json" "$FreshPack" P01 --cloud-walk --night-glass glide --pulse-stops
~~~

`$Dress` is this PR's Tools/MeridianDress directory. `$Pulse` and `$M02` are the pinned #173 and #104 roots below. `$Original` is the untouched private pack_EastReachesM02. Use Python 3.12, Shapely 2.2 and Git. Choose a fresh short `$FreshPack` outside all source and original pack folders. Omit `--reduced` for the full galleries, room depth, vegetation and street lighting.

The patch touches only `bake.py` and `avenues.py`. It calls the original #173 cabinet artist on accepted style-5 bases, including the luminous loops, panel and orbits in the cell's Detail mesh. It skips `pulse.instruments()`, both prototype meshes, the directory and all service binding. The cabinet count is `pulse_visual_count` and the positions remain in `guide.json` under `pulse`. There is no `pulse_count` service marker. Use the same installer and materials bytes from bake through import.

## Reproduce without a U01 working tree

Use this route **instead of** the fast path if starting clean. It produces the complete authoring tree plus a reconciled installer. It stages text only. Choose an unused sibling folder outside Unreal and Git.

~~~powershell
py -3.12 "$Dress/prepare.py" "$Stage" --repo "$Clone"
py -3.12 "$Stage/Tools/MeridianFuture/bake.py" "$Stage" "$Original/manifest.json" "$FreshPack" P01 --cloud-walk --night-glass glide --pulse-stops
~~~

Use a clone containing the five heads. Alternatively use `--tree` with the pinned files at their original paths or `--public` for direct pinned public source. [STAGE.json](../../Tools/MeridianDress/STAGE.json) lists all 28 inputs and 26 expected output files with UTF-8 LF SHA-256. #163's after_160 installer hunk expects #108's original editor body. Preparation defers #160's editor hunk, applies #163, restores the walk checks and tags with GardenInstaller.patch, then adds P01. It never reads the private map or starts a bake. Never swap the two routes' installers after baking.

| PR | Git head | Required files or layer |
| --- | --- | --- |
| #104 | `3843b8a736fe376f4d3a74446e413ceb8fd020ef` | Art/Meridian layout, Tools/Meridian architecture, civil, forms, helios, plan, streets and Native/Atlas/native_preview_review.json. StreetGuide, cartography and table emitter for the later atlas. |
| #108 | `560f003e4d82fcb4c70fc83eaf3855e14ba1b85b` | Tools/MeridianFuture and Source/ElasticBandManV2/MeridianFuture/EBMMeridianLighting.h and .cpp |
| #160 | `af8f63f7483e6599905d79681845d9ae6f37db9c` | Tools/CloudWalk/after_108.patch and cloud_walk.py |
| #163 | `219f2b826ba4b1790313f6763292d57d44b0bca2` | Tools/NightGlass/after_160.patch, lamp_street.py and optics.py |
| #173 | `8bfa8ed90862b3405377bead1d9d77a6498c5c4d` | Tools/PulseStops/pulse_columns.py only |

## One private child

- Start from the current integrated copy retaining the #104 native district. #186's Camp and Combat receipt records the original M02 map SHA-256 `3356d55ead3f666fedbb51e9ed48206d3c673f15cfe2f581a8c168b193bf01af`. Original pack manifest SHA-256 is `9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b`. The exact package is the #104 review's `new_map`. Keep the private donor and previous shortcuts. Do not rerun the base install or copy an old world, host or terrain over it.
- The sole added native actor class is `/Script/ElasticBandManV2.EBMMeridianLighting`. Keep those two #108 files beside the existing Environment folder with EBMDayNightCycle.h/.cpp and EBMDayNightRules.h. Retain the current ElasticBandManV2 module, normal game mode, editor Python, Editor Scripting Utilities and Geometry Script. No #109, #137, #139, #141 or #181 runtime dependencies. Never run services_editor.py.
- Expect `manifest.json`, `guide.json`, `lamps.json` and one `<mesh id>.json.gz` per entry. Look for 1,271 furnished street floors, six retained hubs with trim, Clock Garden's 421 m spire and 22-turn road, CloudWalk's four layers, the 381 m garden, LightArt and luminous pavement columns. Upper rooms are a material effect. The single existing active clock drives `EBM_Night` and a maximum of 12 direct beams in this preset. Check unique movable Sun/SkyFill bindings and refresh rooms after streaming. Without an active clock the city defaults to daylight.
- On a clean private source level with all blocks loaded, no PIE, set `EBM_FUTURE_PACK` to the new pack and `EBM_FUTURE_ACTION=record`. Execute the matching `Tools/MeridianFuture/install_editor.py`. Review `survey.json` including package, actor inventory and transform. Set `EBM_FUTURE_REVIEWED_SHA256` to its actual `source_sha256`. For a reviewed later descendant also supply its exact `EBM_FUTURE_DESCENDANT` package. Set `EBM_FUTURE_ACTION=install` and execute once. Use a new revision and pack for each retry.
- Expect `<source package>_P01`, `/Game/Generated/MeridianFuture/P01/Materials/M_Future_<layer>`, `/Game/Generated/MeridianFuture/P01/<layer>/SM_<id>` and `installed.json`. Only matching `EBM_MERIDIAN_2526` static actors named `Meridian | Block_NN_NN_{Structure,Brick,Detail,Facade}` with the original mesh, layer tags and transform are hidden and collision-disabled on the child. They remain recoverable. Preserve all approach, roads, hubs, existing ground, seam and Zermatt actors. No change to saved data.

## Connected world and atlas

Preserve `/WoodlandScenery/` and the existing M02 package stem. Keep the default map and release shortcuts unchanged during review. The #104 optimized atlas and preview-spawn suffix checks target the old package. Use the real child for fresh checks, including the old turn lip, same-pawn crossing both ways, original ground and resort joins. Earlier receipts do not authorize the new child.

After actual review only, use the staged #104 `Tools/Meridian/build_shared_cartography.py` with original manifest, new installed.json, original site.json, fresh child runtime review, actual child .umap and a fresh atlas output, in that order. Pass pack, that atlas, child review and final atlas output to the staged `Tools/MeridianFuture/atlas.py`. Require the real `future_pack_sha256`, `helix_surveyed` and, for the extra pin, `cloud_walk_surveyed`. Use #104 Native/Atlas/emit_atlas_table.py in a fresh scratch root with `MeridianFit01/MeridianAtlasPreview.json` and an empty `Source/ElasticBandManV2/`. Reconcile the resulting EBMMeridianMapIndexOptimized.inl for the exact child beside ZermattIndex. Do not relax package checks, flatten stacked decks into routing or release services.

Dot owns all native import, fitting, checks, rendering and deployment. Astra supplied source only. Rollback is reopening the preserved parent with its original atlas.
