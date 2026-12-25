# Meridian Horizon | H01

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source. The pack adds exactly three exterior artworks on a fresh copy of fitted E1. The target ends in `_P02_H01`. E1 remains the rollback map and the Marquee E2 option stays unused. Native import and acceptance remain with Dot.

## The three views

| Work | Site and backing | Intended view |
| --- | --- | --- |
| **Dawn Loom** | Meridian Way, M0002 and M0049. Four shoes on the brick lintels at Z 4.118 m. | Look east from the western entry toward (59.735, 0.6635, 14). The two opposing gables carry a skew double arch. Two banks of folded porcelain sails leave a view of the sky around the gold sunrise aperture. No post on the street. |
| **Cloud Koi** | Viaduct Street, M0591 and Fold and Fly M0628. The solid top fascias carry cables at Z 20.105 and 13.305 m. | From the Fold and Fly approach look toward (661.8, 450.1, 10.4). See the paper fins, forked pennant tail, copper scales and string of bubbles against the sky. The four cables terminate at an inclined ring. |
| **Pearl Cascade** | Second Hand M0823 on Pearl Ring. Pairs on the first two balcony fascias at Z 27.573571 and 51.262143 m. | From the opposite pavement look up over the bell sign. Follow two curved ribs from the hanging seed-shaped planters to the flowering crown. The eight planted shells are decorative, with sloped keels and no walkable platform. |

Coordinates use local metres. [Sites.json](../../Tools/MeridianHorizon/Sites.json) records all 12 independent attachment positions in city metres and UE centimetres, the backing groups and #199's existing approach points. The eye positions are references only. No camera is spawned or moved.

The ledger uses the building transforms from the original Meridian survey. The first two mounts use the 3.96–4.18 m solid room cap and its 0.14 m projection. For the other three buildings the front of each solid shelf follows the reduced P02 profile, including the sail's tier-dependent lean, taper and 0.38 m edge. The shoes sit in the lower band below the existing luminous trim. The bake independently resolves the centre and four corners of each shoe on the original private Structure triangles, with a 0.35 mm plane tolerance. It writes the actual triangle IDs and source mesh hashes to `contacts.json` or stops on disagreement. The editor then checks those four mesh owners and transforms in the fitted E1 level.

## Private assembly

Use the six files under `Tools/MeridianHorizon` together. The public donor is the full #196 tree at `b47ac9500820758dde28fa75b072e2a166204443` or this PR. Use Python 3.12 with the standard library. The bake imports only the pinned original mesh writer and this artist. No new model, texture, material or third-party package is required.

- Keep the original private P02 pack, including its guide and four Structure payloads, and the accepted E1 pack with its manifest and anchors. E1 pack SHA-256 is `4040fc054a820ba14581802dfc2d35249c4e9f33a8dad075d06582ca7b1aabc8`.
- Fitted E1 includes #198 at `847b7aea2e3a9f76c494255e7c8721c4205d755f`, the #197 finish at `f4789e3ae8fa1fa860b24867fb0d202e5cdec99c` and the private F2 donor. E1 level SHA-256 is `9832ea8344ebe1c19b6b372fc6af0ca365dc2fe71b6192812f0a0aec7d64f502` from Dot's 13:50 UTC receipt. Reconcile a newer native donor before changing the pin.
- In a separate copy of the fitted #199 host at `3371f58015cf0e9c1744b4795746f9e0a9ed5023`, apply `H01_native.patch` after the E1 atlas and lighting edits. This registers H01 explicitly and requires all three unique artwork IDs along with every prior E1 check. It lets the same bounded light owner recognise H01. Keep the existing day/night flag `-EBMDynamicDayNight`.
- Where Dot has adopted #199's `native_exposure_e1.patch`, apply `H01_exposure.patch` afterwards. This adds only the H01 package to the existing outdoor condition. If the E1 tuning has moved on, retain Dot's newer numbers and add just that identity to the final condition. Leave cameras, mobile limits, QA code, Zermatt and the gameplay host unchanged. The old E1-only camera witness rejects other package names.

With the source checkout as the working directory and both private pack paths set, choose a fresh short private destination outside Git, the project and existing packs.

~~~powershell
$Out = 'D:\EBM\H01'
py -3.12 Tools/MeridianHorizon/bake.py "$PWD" "$P02" "$E1" "$Out"
~~~

1. Review `contacts.json`, `manifest.json` and the three compressed mesh files. In the isolated UE 5.9 editor open the clean E1 level, all actors loaded, PIE closed. Retain Geometry Script, Python and Editor Scripting Utilities. Set `EBM_HORIZON_PACK` to the output folder, set `EBM_HORIZON_ACTION=record` and run `Tools/MeridianHorizon/install_editor.py`.
2. Review `survey.json`. Set `EBM_HORIZON_REVIEWED_SHA256` to its source hash, set `EBM_HORIZON_ACTION=install` and execute the same script once. It duplicates E1 and adds three unshadowed, noncolliding static meshes under `/Game/Generated/MeridianHorizon/H01/Detail/SM_<work>`. It reuses E1's Lantern material with the original public night schedule. `installed.json` records the new level hash. No original material slot, collision response, S1 shop, C1 fitting, F2 instance, vehicle or service is edited.
3. Expected inventory is 10,884 inherited actors plus three. Keep the 23 E1 art cells, 25 road and cycle material assignments, 8,082 mounts, one beam owner, 1,736 furniture blockers, existing doors and landing routes. Inspect day and night from the original ground approaches, check the centre opening, hanging clearances, skylines, close-up seams and any private overlaps. The art has no collision or traversal affordances. Check the original rooftop routes, walking, minimap and Zermatt before promotion. The earlier entry lip and terminal helix issue are outside H01.

All generated files, map binaries and local material dependencies stay private. Reopen the preserved E1 level with its original host to roll back. No bake, compilation, Unreal session, screenshot or gameplay test was run by Astra.

