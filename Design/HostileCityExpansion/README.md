# Hostile City native expansion — 23 December 2026

Owner request: build the bad city inside the existing persistent Unreal world, not a template or standalone level. Mandatory V2 Game Plan consulted, existing freight quarter is the entry and every previous district is preserved.

## Native result

- New successor `AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityD`, original showroom SHA256 unchanged. Duplicate and safe site survey, 8,473 prior actor transforms verified numerically, 646 additive actors; 220.2 m terrain-conforming boulevard with shoulders, markings, open gateway and lamps.
- Eight open-ended enterable blocks, each distinct frontage: Central Research Lab, Government Records & Security, Containment Annex, Abandoned Tenements, Flooded Works Pump Station, Derelict Transit Depot, Industrial Power Hall, Scrap Exchange Warehouse. 24 native floor and capsule checks, 32 native road floor checks, all passed. Foundations extend to surveyed terrain; no hidden friendly-city edits.
- Forty-six actual placed props, eight distinct installed lab-equipment and junkyard assets; no Friendly City furniture. Sixteen new combat markers using the existing target/pursuit/reward system (two level-6 and level-8 wardens), in addition to the seven existing freight encounters. D3D candidate C spawned 23/23 existing and expansion enemies; opt-in combat kill/reward smoke remains pending.
- Localized hostile mood volume and map pins; guarded atlas adapter adds road, walkways and region caption. Geometry pass successful; native commandlet reports pre-existing FireSafety Hint Blueprint errors, unrelated to this addition. Earlier attempts A/B were not promoted; C passed general floor checks and opened, but its first visual review revealed reversed road faces and inadequate lab lighting; D corrects both.
- Separate desktop shortcut, map-hash guard. No private/licensed uassets, map binaries, personal data or imported masters on GitHub; package paths are dependency references only.

## Run

Use existing Windows AssetShowroomCandidate-20261223 project (native asset dependencies from the shared private installation, not a fresh public checkout). Copy `east_reaches_plan.py`, `northern_reach_plan.py` and `build_city.py` to Saved as `HostileCityBuild.py`. Existing showroom receipt/catalogue must be present. Run the UE 5.9 Python commandlet with the build script in NullRHI. The script refuses an existing target or altered base. It validates native geometry and writes HostileCityExpansionReceipt.json. The D suffix is the verified local build; a new unique suffix is required for a subsequent isolated authoring run.

Run apply_atlas.py against the project directory; exact source anchors protect unrelated code; compile native Editor target. Copy Play-HostileCity.ps1 to project Saved. The normal launcher opens at the entrance, not at an enemy. Opt-in EBMHostileFreightSmoke now expects 23 enemies in the expanded map and selects a new low-level guard (not original freight).

## Remaining

This is the first expanded district, not a completed city. Actual walkable upper levels, deep underground labs/hatches, functional chemical damage, train operations, animated owner-selected hostile creature assets and full boss-specific mechanics remain future work; the visually marked sump is not a damage trigger. Existing game mechanic remains unchanged. Visual review and runtime combat acceptance pending.

01:58 corrected D: road winding reversed to the native visible/collision-facing orientation, raised surface 18 cm on native samples and tapered shoulders. All 32 road traces now specifically hit the actual authored road (rather than underlying terrain); 24/24 building checks and 8473 unchanged prior transforms passed again. Interior lights are movable, measured 180k lumens at 3.5m rather than near ceiling, with cold lab and amber industrial tones. D map SHA 7403CBCCC012D375C100B9DE5A82FB5C3C8857EED61805CDF657D4DB7B94F04A; original showroom untouched. UE atlas/combat adapter compiled 6/6. D visual acceptance pending.
