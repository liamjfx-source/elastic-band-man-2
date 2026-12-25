# Meridian skyline and Clock Garden

V2-024B brings the futuristic city brief to the registered #104 layout. These are source assets for a private UE 5.9 duplicate. Native verification and a deployment decision remain with Dot.

## What changes in the copy

- Retain the original road network, survey transform, road approach, six landmark buildings, forecourts, lift and fleet ownership. Replace the visible sealed ordinary blocks on the child with 1,271 furnished street floors. Each keeps its own door, yaw, address, width, depth and original flight height limit. Higher floors are façades.
- The agricultural and industrial edge has folded solar roofs. Deeper in the city, bowed glass, curved fins, luminous mullions, planted terraces and differently coloured districts lead to Clock Garden. Street markers and luminous frontages use Meridian's own 11 emblems and two-letter codes. Both faces of a street marker show the same ward. The colours are independent of the symbols. The garden ponds are shallow decorative features.
- At Far Harbour, the design adds a 10 m two-way helix of 22 turns to a 225.5 m turnout. It has an uninterrupted deck, barriers and separate edge lights. The 421 m landmark has a double garden ring. Four small pads on the 381 m deck are the only new landable surfaces. The top of the climbing road and the sky garden are distinct. No automatic car steering or shortcut to the top.
- The existing clock controls room and pavement light. The independent pool is capped at 12 movable, unshadowed direct lights in the normal preset and four in reduced mode. Android and iOS default to emission only. All output and geometry density remain tuning candidates. No exposure change. No new sun, vehicles, wallet or input owner in this PR. Passenger taxis are separate.

## Donor and scope

Use the detached #104 source at 3843b8a736fe376f4d3a74446e413ceb8fd020ef and its private M02 pack. Keep #99, #103, #105–107, #102 and all separate candidate work. Use a cold isolated copy of the latest coherent donor. Do not copy public EBMWorld over the private one.

The reference map is the exact package named by Tools/Meridian/Native/Atlas/native_preview_review.json at #104. Its SHA-256 is 3356d55ead3f666fedbb51e9ed48206d3c673f15cfe2f581a8c168b193bf01af. The original pack manifest SHA-256 is 9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b. A later isolated map may descend from that M02 geometry, with the same secondary blocks and transform. Review and record its actual package, hash and local changes separately. If the underlying mesh set or transform changed, reconcile this source against those changes first. Never rename an unrelated map or manufacture a survey.

## Generate the assets privately

Python 3.12, Shapely 2.2, clean #104 text checkout, private pack, fresh short output. Set the paths to the local equivalents. Run the following in the V2-024B checkout. The source pins the #104 files it imports. It leaves them untouched.

~~~powershell
$Upstream = 'D:\EBM\M02source'
$Original = 'D:\EBM\MeridianFit01\pack_EastReachesM02\manifest.json'
$Pack = 'D:\EBM\SkyU01'
py -3.12 Tools/MeridianFuture/bake.py $Upstream $Original $Pack U01 --reduced
~~~

Use a different package suffix, a new output and a fresh unmodified donor to generate the denser version without --reduced. The two presets share street floor collision, grade and flight layout. Furniture and detail density differ. Keep the private pack with manifest.json, lamps.json, guide.json and each referenced mesh. The hashes in the pack identify local output. MANIFEST.json here identifies the public sources.

## Load an isolated candidate

1. Copy only Source/ElasticBandManV2/MeridianFuture to the private module beside Environment. Retain AEBMDayNightCycle and its existing Sun and SkyFill bindings. Build ElasticBandManV2Editor Win64 Development with the editor closed. Keep the normal game mode and existing C++ dependencies.
2. Enable the existing Python, Editor Scripting Utilities and Geometry Script tools. Open a clean private duplicate with all relevant actors loaded and no PIE. In Unreal Python set these process variables, then execute Tools/MeridianFuture/install_editor.py with Execute Python Script.

~~~python
import os
os.environ['EBM_FUTURE_PACK'] = r'D:\EBM\SkyU01'
os.environ['EBM_FUTURE_ACTION'] = 'record'
~~~

3. Read survey.json. Verify that the private branch is disposable, the old block assets have not been modified in place, the approaches, taxi columns and Clock Garden remain clear of private additions, the new upper volumes suit native collision and no play session is active. The record operation changes no map. If this is a later descendant, also set EBM_FUTURE_DESCENDANT to the exact reviewed child package from survey.json. Review it on its own merits.
4. Set EBM_FUTURE_REVIEWED_SHA256 to the current reviewed source_sha256 in survey.json and EBM_FUTURE_ACTION to install. Execute the same script once. Windows must be able to save the existing long paths. It duplicates the level with the revision suffix, creates /Game/Generated/MeridianFuture/U01 and records installed.json. Old Block actors are retained on the child with visibility and collision disabled. Failed revisions stay separate. Preserve the source level, active shortcut, map receipts and previous saves.
5. On fresh load verify real mesh collision after cooking. Check no phantom sealed entrance remains. Preserve the original clock's single owner. RefreshRooms after any district stream. If no active clock exists, the lamp pool assumes midday and materials remain in daylight. Inspect the reported EBM_Night bindings and the actual source temperatures against daylight, dusk and night. Material compile and lighting coverage require real rendering.

## Atlas and services

The #104 native table guards an exact map package. Do not relax it. Rebuild using #104 build_shared_cartography.py with the original manifest, the new installed.json, the original site, a fresh runtime review on the actual child, its .umap and a fresh child-atlas.json. Keep every prior receipt gate including the Zermatt checks. Record future_pack_sha256 from installed.json's pack_sha256, and helix_surveyed only after actual geometry review. Use those fields in addition to the #104 review fields.

~~~powershell
py -3.12 Tools/MeridianFuture/atlas.py $Pack child-atlas.json child-runtime.json final-atlas.json
~~~

Use final-atlas.json in a fresh private #104 Native/Atlas/emit_atlas_table.py work area as MeridianFit01/MeridianAtlasPreview.json. Reconcile the generated table with any newer atlas on this exact child. Keep MeridianIndex and ZermattIndex together. Never flatten 22 vertically separate laps into pathfinding. Only the entry and one plan-view turn are added. There is no new teleport destination. Preserve the provisional service fence. A separate native service clearance is still required before activating #101 or passenger service.

## Wayfinding

The owner's reference was about lighting. Keep the luminous streets, sky gardens and glass architecture. Use the native ward names and original signs. The new guide.json includes ward_signs keyed by the same ward as each address. A future map can reuse each code, emblem and sRGB value. The taxi emblem matches the rising wings of Zenith. Only an actual stand lettered TAXI indicates an air cab.

| Ward | Sign | Emblem |
| --- | --- | --- |
| Mills | MI | Wheel |
| Weavers | WE | Weave |
| Kilns | KI | Spark |
| Academy | AC | Book |
| Water | WA | Waves |
| Canopy | CA | Leaf |
| Pearl | PE | Shell |
| Port | PO | Anchor |
| Orbit | OR | Ring |
| Zenith | ZE | Rising wings |
| Bay | BA | Sail |

Build a fresh revision from the original sealed geometry if an earlier lettering pass was already generated privately. Never layer both streetscapes on one level.

## Native checks for Dot

Verify that the existing pawn can walk from the current world to Relay Works, use the original landmarks, enter different street floors and reach Far Harbour. Inspect the plantings at child height, the cycle strips at the crossing, sight lines, all clear doorways, wraps, low camera, lift shafts, room furniture and any private actor overlaps. Check daytime and night shaders, sign glyphs, poles, leaks through walls, pools at entrances and around the curves. Compare GPU, draw counts, memory, collision cooking and performance in each preset.

With transport cleared, drive the new junction, two-way ascent, turnout and return. Inspect wheel fit, overhead clearance, safety rails, steering and camera near the penultimate lap. Inspect the flight columns, the original four traffic lanes, approach, hover, five support traces, exits on each garden pad and return by air. Publish the integrated source and native results separately. No author compilation, tests, rendering or acceptance occurred.

Rollback uses the unchanged donor and earlier build. Omit this folder and the two source files as a unit. Preserve any failed candidate for diagnosis. Leave all private materials, game binaries, generated map data and player information out of public commits.

