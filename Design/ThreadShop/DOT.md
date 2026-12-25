# Wardrobe at the Woodland shop

Try one of three hats with any one of three belt bags. Each slot can also be bare. Outfits are cosmetic. There is no change to stats, combat gear, carrying capacity, skin, palette, starting money or the permanent mouth.

| Piece | At the counter | At the bench | Crafting XP |
| --- | ---: | --- | ---: |
| Sunrise peak | £8 | 1 Fabric + 1 Rubber | 16 |
| Leaf bucket hat | £11 | 2 Fabric + 1 Plastic | 20 |
| Snowbell hat | £14 | 3 Fabric + 1 Rubber | 24 |
| Signal belt | £14 | 1 Fabric + 1 Metal | 16 |
| Acorn pouch | £9 | 2 Fabric + 1 Rubber | 20 |
| Orbital pack | £24 | 1 Fabric + 1 Electronics | 16 |

Prices, supply costs, XP, clearances and twelve seconds of free try-on time are provisional choices. All materials come from #145's real stock. No new raw material, currency or premium item.

## Native integration

1. Keep the current Classic Coil candidate with the active 47-bone #110 pose layer and #145 Journey, Workshop and Storybook plus the #155 VillageJoin. Copy the four source files under ThreadShop beside those directories. Apply Tools/ThreadShop/village.patch once to the active VillageJoin headers and EBMShelves.cpp. Keep all newer entries if a shelf hunk needs transposing. The only install is in EBMVillage::Install on the ordinary local character. The component binds when the real mesh exists.
2. Place the two unchanged #104 forms.py and materials_editor.py files in a sibling Tools/Meridian folder. With Geometry Script and Python available outside PIE in a fresh isolated project, run Tools/ThreadShop/import_editor.py. It checks both helper blobs and refuses any prior W01 directory. Include /Game/Generated/ThreadShop/W01 and its material and seven static meshes in the candidate cook. No character, animation or map is opened by the art source.
3. Use `-EBMThreadShop -EBMStartMenu -EBMJourneys` with the current Classic Coil options in a disposable named slot. Select **Gear and discoveries → Wardrobe**. Try an unowned piece, close the book, and move. The temporary choice applies on the current body for twelve world seconds. It never adds an item, takes money or enters the save. It clears on session changes, attachment, taking another piece, expiry or defeat.
4. Stop beside the registered counter during its existing hours to buy. At the real workbench choose Make. Both require confirmation. A single #145 change consumes money or materials, records the receipt, adds one standard inventory item, emits the corresponding fact and sets the matching wardrobe slot. Only actual crafting awards XP. Re-wear or remove an owned item anywhere the chapter permits. Save normally. A wardrobe v1 page accepts only a one-to-one garment and receipt match, with each selection owned and in the correct slot. Equipment is retained after changing clothes.

## Fit and failure behaviour

* The pattern origin for a hat is the original head centre in Tools/HeroFour/hero.py for choice 1. The head and spine_01 reference offsets come from Tools/ClassicCoil/skin.py. Runtime neutral correction uses the original reference hierarchy as in the ski fitting. The vertical adjustment is measured from the 132 cm deformation plane in Tools/ClassicCoil/weave.py. The driver reads the actual Squash and Stretch targets including prefixed channel names. Facial animation and skeleton writes remain with the host.
* Three transient, movable, unshadowed, noncolliding components follow the original pose after skeletal updates. Acceleration deflects the little enamel tag around the back pin. The tag is damped and bounded. A discontinuity clears its momentum. No gravity or movement is applied to the player. Crouch, tight roll, attachment, hidden or absent body and invalid poses hide the accessories. An alternate vehicle rider is deliberately outside this first fit.
* The changing room is unavailable if the art library, rig or morph bindings are absent. Existing garments and choices remain readable through their registered validator even with the switch off. Never load a slot containing these products in an older build lacking its reader.

Dot retains all native work. Inspect clearance at the mouth, the brim and back pouch across palettes, LODs, stretch, landing, shoulder rotation, hang, roll exit, ski and vehicle transitions. Check the free preview, confirmation, cancelled trades, full costs, duplicates, a saved mix and cold reload with a second slot. No native execution, testing, build, import or screenshots by Astra. Omit the switch to disable the feature. To remove source use the previous isolated level and pre-feature slots, reverse only village.patch and omit the new module and W01.
