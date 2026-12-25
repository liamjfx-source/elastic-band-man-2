# Meridian interiors | The six makers of Starling

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source. Dot owns the isolated import, actual furniture, native acceptance and deployment. Transport, shop transactions and other M02 services remain disabled.

**Start with [the six named rooms](SHOPS.md).** The only additions are under Tools/MeridianInteriors and Design/MeridianInteriors. Copy those alongside a read-only #191 `19aae29b32a0816bf6d51b4f74361dabc6a6326e` source checkout and retain the original private P02 pack. No application of older Meridian patches is needed. The P02 geometry, public art, 963 previously built groups, street furniture, clock, gameplay code and private assets stay in place.

| Stage | Starting map | New output | Additional work |
| --- | --- | --- | --- |
| S1 | Exact P02 | Six individually placed shop assemblies | Six static meshes, six actors, roughly 0.2–0.5 million triangles |
| C1, optional | Accepted P02_S1 | 1,265 other addresses across 138 original 180 m cells | 138 static meshes, 138 actors, roughly 0.8–1.4 million triangles |
| Local furniture | Reviewed room zones | Only pieces Dot approves and fits | Count depends on resolved stock, real dimensions and performance budget |

These are source estimates. The generator prints actual triangle totals per mesh and records them in the private manifest. Each geometry stage uses the existing P02 Detail material and day/night channel. There are no new lights, shaders, ticks, services, collision assets or gameplay classes. Neither art pass populates the local furniture zones automatically.

## What stands out near the till

Each shop has its own display wall, illuminated name and owner plaque, product rails, focal ceiling piece, sampling area on the existing counter, textiles, planting, surface finishes and aisle medallion. Signage uses Meridian's original stroke alphabet. The products match the six addresses and the existing Kite Post story.

| Address | Visual focus | First local selection to consider |
| --- | --- | --- |
| M0053 Spool Works | Perforated brass reels, ceramic thread guides and crossed yarn on a winding line | Bench with tools, stocked narrow metal rack |
| M0628 Fold and Fly | A three-stage folding study, flight of creased paper planes, wall kites with bows | Print rack and a paper-covered work table |
| M0446 Small Print | Eight Starling dies, alignment marks, ink rollers and raised type specimens | PrintRack variants, proofs and binding table |
| M0823 Second Hand | A geared clock, spun copper bells with clappers and seven graduated chimes | Small-parts storage and a repair bench with lamp |
| M1011 Sail Loft | Layered sails, cut fabric bolts and five suspended strips of stitched sailcloth | Sailcloth storage and cutting table |
| M1204 Sky Glass | Orbit tracks, faceted sky beads, constellation samples and hanging planetary discs | Laboratory cabinet, instrument bench and charts |

## Optional second pass

Use the **same original P02 pack and source**, a separate fresh output and a new two-character revision. Keep the first six addresses and the matching S1 receipts. Use the commands below with the short private paths already selected for S1.

~~~powershell
py -3.12 Tools/MeridianInteriors/bake.py "$Source" "$P02" "$C1" C1 --streets
~~~

Open the clean S1 child. Set `EBM_INTERIOR_SHOPS` to the S1 pack folder and `EBM_INTERIOR_PACK` to the new C1 folder. Use the same record, review and install sequence in [SHOPS.md](SHOPS.md) with the S1 **map** hash from the fresh C1 survey. The street pass rejects missing shops, reused revisions and duplicate addresses. It never re-emits the six named rooms. It creates `/Game/Generated/MeridianInteriors/C1/Detail/SM_Rooms_NN_NN_Detail` and a separate 259-character child. Retain the exact P02 and S1 maps and shortcuts.

The other street floors follow the existing physical layouts. Ward, address, style and furniture variant select one of the four compatible programmes in each row. The art includes an enamel mural, floor treatments, ceiling strips, a panoramic side print and small table or display details. Each programme requests two complementary local arrangements where they fit.

| Original P02 furniture | Programme choices |
| --- | --- |
| Desk and bench | Wayfinder, Bindery, Green room, Signals |
| Paired seating and tables | Reading room, Tea garden, Picture house, Cloud lounge |
| Display plinths | Tide pool, Prism, Seed library, Observatory |
| Stock islands and rear desk | Morning bread, Orchard, Repair studio, Loom |

## Local assets and clearances

Use [the placement contract](FURNITURE.md) to match local assets. The shop geometry and optional street geometry remain independent of those meshes. For both passes, finish the art children before changing either map for furniture, or use a separate copy for the local fittings. The next pass requires the recorded source hash. Keep all resolved assets and metadata private.

## Map identity and acceptance

- The P02 marker gate in #191's later `fe5c78736b2c12d70515cef1617ff087ead9eb0d` supplement matches an exact package. Keep both approved parent identities. On the isolated candidate, extend the dressed check to the precise new name from installed.json only after that child is accepted. Use the *original* tag counts plus six unique `EBM_MAKER_Mnnnn` tags, and for C1 also 138 `EBM_INTERIOR_STREET` actors. Neither group has `EBM_MERIDIAN_FUTURE`. Preserve the original ground, road, structure, Zermatt and service checks. Avoid prefix or suffix matching.
- If the final parent and child use different map names, the previous atlas gate alone will omit the new child. Keep its review and package/hash receipts separate. Check the same linked world, original six pins, entrances, camera, materials, lighting, bounds, actual walking and cost before release. No change to the provisional junction lip or the previously missed terminal helix sample.
- Roll back by reopening the previous private candidate with its matching atlas. A failed attempt stays separate. Use a fresh letter and digit on retry. There are no changes to personal saves, live controls or the original map.

Astra has not executed the bakes, importer, native builds or tests. The material fit, render, actual asset selection and map acceptance are pending with Dot.
