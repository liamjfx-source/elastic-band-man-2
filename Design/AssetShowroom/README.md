# Temporary asset exhibition centre — 23 December 2026

Owner requested an in-map temporary browsing centre for Frankie; developer-only selection, not actual purchases or inventory items. The current verified Astra Shops world (PR #35) is the baseline. Original map, licensed/private asset files, and user shortcuts are preserved.

## Native inventory
Unreal Asset Registry counted 2,460 actual /Game mesh assets: 2,132 StaticMesh, 328 SkeletalMesh. All variants and generated world pieces are counted, not claimed as 2,460 distinct real-world objects. Textures, materials, animations, Blueprint logic, maps, engine meshes, and uninstalled marketplace entitlements are not physical displays or included. Private model catalogue stays in local candidate Saved, never public GitHub. `catalogue.py` assigns one ID per exact path in twelve departments, 12 models per page:
- Home & furniture 49; shops & food 372; hospital & science 21; vehicles & roads 67.
- Trees & shrubs 414; plants & foliage 213; rocks & quarry 138; industrial & utilities 201.
- Characters & rigs 4; theme park & leisure 835; buildings & world pieces 46; terrain & alpine 100.

## Reproducible native build
Run on isolated AssetShowroomCandidate-20261223 project copy with prior private AstraStorefrontReceipt. `survey.py` inventories real mesh class and paths; wide ray survey was inconclusive. `survey_sites.py` recorded terrain actor bounds; `build_centre.py` performs short actual Pawn floor traces in a new duplicate, found unobstructed South Link grassland site (60000,-5100 cm, floor 146.50 cm, max original terrain 116.50 cm); original world hash unchanged. Building 96x72m, 453 actors, 144 pedestal stands, 12 named departments, bright fixtures, map marker and walkable entrance ramp. Native commandlet emitted EBM_SHOWROOM_MAP_PASS 453 actors 39 clear floor checks, exit1 for pre-existing extinguisher Hint Blueprint errors. Actual source map SHA 9D4A55E404908749384A5BEF021600EB3EF3C9AD121C70107AAB5AD90D182155; successor AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomA SHA256 281078BE678B4772B32C4A7D76832205E56A7D8AA1B6F14A15AF61375649BD80.

Generate local Saved/AssetShowroomCatalog.json using catalogue.py on inventory; overlay EBMAssetShowroom.h/.cpp and add Json module to native Build.cs without replacing other dependencies. Only the nearest department page loads 12 soft-referenced meshes at once. Each model has ID, source name, real dimensions, preview scaling label; previous/next walk-on pads and P to save nearest model to private Saved/AssetShowroomWishlist.txt. No prices, purchases, player economy or input control changes. Native compile and first-page / page-roundtrip and visual verification pending. Source-only branch, no main merge.
