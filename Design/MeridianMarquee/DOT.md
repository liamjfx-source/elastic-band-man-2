# Meridian Marquee | Dot's E1 handoff

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source. Windows import, shader compilation, native checks, screenshots and the release decision remain with Dot. There is no new runtime class. Keep all existing transport, traffic, vending and shop service gates closed.

## First copy

Use this PR's entire `Tools/MeridianMarquee` folder and the public source tree at #196 `b47ac9500820758dde28fa75b072e2a166204443` or a full checkout of this PR. The private F2 map, existing classes and assets, and **original P02** pack are separate inputs. Keep the previous launcher, map receipts and saves. Do not rebake P02, replay the interior passes or import new furniture.

From the source checkout use Python 3.12 and Shapely 2.2. Point `$P02` at the original private pack folder containing `manifest.json`, `installed.json`, `lamps.json` and `guide.json`. Choose a fresh short output path outside every project and checkout.

~~~powershell
$Source = (Get-Location).Path
$Pack = 'D:\EBM\MQE1'
py -3.12 Tools/MeridianMarquee/bake.py "$Source" "$P02" "$Pack"
~~~

1. The default is `--revision E1 --extent boulevard --surface preserve`. Review the emitted `manifest.json`, `anchors.json`, `native_atlas.patch` and one `Marquee_ii_jj.json.gz` per occupied 480 m cell. One shared art material and at most 36 new static actors. The bake uses the P02 guide, 8,082 original mount rows and the reduced layout, including the true 43 m shelter candidate spacing.
2. Apply **only** the generated `native_atlas.patch` to the private F2 host containing #195's corrected `EBMMeridianMapIndexOptimized.inl` hunk. This checks the exact new package and per-cell tags, then retains all F2, C1, S1, P02, M02 and Zermatt guards. Review any private host drift against that single hunk. Keep the current game module and other area indices. No Zermatt source replacement or new teleport.
3. In the isolated UE 5.9 editor, open the clean `_P02_S1_F2` donor with all actors loaded and PIE closed. Keep the existing Geometry Script, Python, Editor Scripting Utilities, lighting and furnishing support. Set `EBM_MARQUEE_PACK` to the output folder and `EBM_MARQUEE_ACTION=record`. Execute this PR's `Tools/MeridianMarquee/install_editor.py`. Review `survey.json`. It requires the F2 file SHA-256 `8ca060050aff4c2869556a82aa58d613b1d4d15da988b934a1a6d7e1c601a62f`, the 10,861-actor inventory and prior map hashes in [F2.json](../../Tools/MeridianMarquee/F2.json).
4. Set `EBM_MARQUEE_REVIEWED_SHA256` to that reviewed source hash and `EBM_MARQUEE_ACTION=install`. Run the same installer once. It duplicates F2 as the 259-character **sibling** ending `_P02_S1_E1`, creates `/Game/Generated/MeridianMarquee/E1/Materials/M_Marquee_Lantern` and `Detail/SM_Marquee_ii_jj` under the same root, then writes `installed.json`. No original actor is hidden, deleted or replaced. New actors are noncolliding, unshadowed and carry `EBM_MARQUEE`, `EBM_MARQUEE_E1` and a unique cell tag. Bindings use the existing `ebm_night=public.meridianfuture` schedule.
5. **One road finish only.** On this saved E1 use Dot's #197 `f4789e3ae8fa1fa860b24867fb0d202e5cdec99c` with the local materials. Pass the exact `installed.json` new_map to `road_surface_editor.apply_to_candidate`. Run the Marquee installer with `EBM_MARQUEE_ACTION=surface-receipt` on clean, saved E1. This last step reads the 24 Road and one Cycle assignments, retained mesh identities, collision profiles and original inventories, then writes the new hash to `surface.json`. Keep the pre-finish receipt too. #197 also selects the approach and the combined road/forecourt material. Inspect those areas specifically. Keep all private dependencies and generated outputs local.

If local asphalt is unavailable, choose `--surface mineral` **at bake time** and omit step 5. This optional texture-free finish overrides slot 0 on the surveyed Public Road components of the new child only. It uses filtered aggregate, mineral flecks, pores and varying roughness, retaining the original pale concrete calculation. It excludes the approach, Cycle, Lines, landings and helix. No new road sheet, displacement or collision. The default Marquee install changes zero road slots.

For a wider candidate select `--extent city` before baking. This adds 142 more addresses, including 13 more roof displays. Use a fresh F2-derived sibling and a fresh pack for each attempt. `--revision E2` is available for a separate comparison. #197 at the stated head accepts E1 only. Do not stack E1 and E2 or apply two sibling patches over each other. `--still` freezes new material motion while keeping the original clock. Roll back by reopening preserved F2 with its matching host.

## What to look for

The first pass spans 26 roads and 11 wards. [Frontages.json](../../Tools/MeridianMarquee/Frontages.json) assigns each site a specific wing, brand, mounting type and optional bearing or blade. The 168 addresses carry 137 façade displays, 21 external roof displays, 34 double-sided blades and 168 civic signs, including 49 destination bearings. Six named maker emblems and twelve original advertising campaigns have different models, silhouettes and lettering. The masked projection slices, moving glints and animated instruments use material time. All names and directions stay still.

| View | Address | Detail |
| --- | --- | --- |
| Meridian Way entry | M0001, M0003, M0012 | Skipjet rollers above the folded roof, Moonmelt ice cream and Sunspoon above the solar lip |
| Relay Works crossing | M0053 | Brass bobbin, Spool Works lettering, overhead blade and the amber crossing approaches |
| Viaduct Street and Crown Street | M0628, M0446 | Fold and Fly paper wing and Small Print plate |
| Pearl Ring | M0823, M0826 | Second Hand bells and Pearl Plaza bearing at Pocket Nova |
| Orion Rise | M0848 | Iriscope shutter and Aurora Forum bearing |
| Exchange Ring | M0736 | Ringrun orbital barrel and Clock Garden approach |
| Observatory Road and Breakwater | M1011, M1204 | Sail Loft ribbon and Sky Glass faceted bead |

Use `anchors.json` for actual coordinates. Each frontage gives its door, local yaw, fitting centres and bounds, UE world centres in cm, world yaw, and balcony lip heights. A sign's arrow points toward its target from the approach 3.75 m outside the door, facing the building. Ranges are straight-line metres, independent of pathfinding. Transit markers identify sites only. Each lamp and canopy entry includes its original key, lens location, ward, model and cell. Look for the willow, kite and orbital lamp silhouettes and the miniature commuter, flower and cut sapphire over existing shelters. The miniature is a display sculpture. It cannot board passengers.

## Protected routes and native acceptance

- Inspect the above sites at child eye height, sideways along both sidewalks, from across the road and from above. Compare clear daylight, dusk and night, letter contrast, glass reflections, legibility at speed, scan aliasing, clipping and material cost. Check the real clock and room refresh after streaming. Retain the reduced beam budget, all prior lamp mounts, Pulse cabinets and district emblems. No new sun, exposure control, lamp owner or actor tick.
- Confirm no door, showcase glass, canopy label, roof deck, taxi pad or landing is covered. Frame feet meet the transom or external lip. Upper accent strips use the solid balcony fascia. The new strips follow the existing path and separator heights, including both crossing approaches at each of six hubs. Keep the white lane paint, cycle arrows, dropped kerbs, porticos, helix and the western join clear. Check shader and geometry costs at each occupied cell.
- Retain the 112 retired blocks, 964 P02 owners, six maker groups, 138 street groups, one furniture owner and 1,736 blockers. Confirm actual walk, atlas, saves in an isolated profile, six named entrances, 1,271 door sweeps, route and Zermatt receipts. The old west lip and terminal helix miss remain separate issues. No services or private files are included. All numbers here describe the source plan or the existing donor. New native results are pending.

