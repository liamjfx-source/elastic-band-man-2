# Moonbus | Independent H01 road commissioning

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as isolated source. No Moonbus clearance is claimed. The existing Skylark trial can proceed independently. This lane has no Skyrail, road-car release, placed actor, additional payment path or M02 enable.

## Inputs

- The unchanged **staging folder** from [#203 ccf414c](https://github.com/liamjfx-source/elastic-band-man-2/blob/ccf414c28176ec838d4d9ba6e9d6195ea0a7ad07/Design/MeridianPassage/DOT.md), with its private receipt and H01Plan.inl. If necessary recreate it in a fresh sibling. Keep Dot's revised private host separate.
- A new trial from the accepted H01 air host, with #203's menu/transaction guards and #150's joined income and sign margins. Retain real H01, the actual T01 and B01 libraries already imported, #115 seated clips and the original Swift mesh. No re-import. Existing clock, PBR roads, Zermatt, controls, progress, lights and atlas stay in place.
- The same read-only original #104 manifest and H01 content hashes as #203. [STAGE.json](../../Tools/MeridianRoadPassage/STAGE.json) records the five changed inputs and their outputs plus all unchanged donor hashes.

## Survey without a passenger

~~~powershell
$Road = "$Here/Tools/MeridianRoadPassage/prepare.py"
$Common = @('--air', "$Original203", '--manifest', "$M02/manifest.json", '--content', "$RoadTrial/Content")
py -3.12 $Road @Common --out "$Survey"
if ($LASTEXITCODE -ne 0) { throw 'No road stage' }
~~~

The fresh output is a **delta**. The two new source files and private H01RoadPlan.inl live under Source/ElasticBandManV2/MeridianRoadPassage. The stage also supplies precomposed versions of EBMSkyTaxi.h/.cpp, EBMCityBus.h, EBMBusCabin.cpp and H01Passage.cpp. Use them only on an unchanged donor. If Dot has native edits, transpose [Road.patch](../../Tools/MeridianRoadPassage/Road.patch) onto the corresponding sites, keeping those edits. Do not install the delta twice. If native changes affect routes, dimensions, world, placement or clearance, a prior road witness does not carry over. The implementation signature covers staged inputs, not subsequent private edits.

Build the separate candidate. Use #203's verified isolated named-adventure arguments **plus** the survey output's additional-args.txt (`-EBMH01RoadSurvey`). Omit both bus switches and SkyWays. Do not combine with #202's taxi witness, auto-exit or a paused menu. A local disposable 38 × 90 cm capsule character must be in gameplay. Survey mode hides the transient cab, disables its picker and never boards, charges, possesses or relocates anyone. A new report is written to `Saved/MeridianPassage/Road_<guid>.json`. Check `H01 ROAD complete n/30 saved=1 service_released=0`. No report is issued on loss of the original session or owner.

The route owner reads the six real courts and original navigation rows from the immutable plan. It checks the same #150 road tags, tyre and centre contacts, static support, allowed paving/cycle crossings, cabin yaw margin, Vehicle and Pawn sweep channels and both docks. Ordinary corridor sampling uses 10 cm on bends and 24 cm elsewhere. A second traversal matches the 36/87 cm static skip steps. The work per tick is capped at 96 steps. This is a geometry witness, not a moving passenger test. The live owner still enforces component health, traffic, boarding and every movement step. No flight result or roof clearance grants road permission.

On any failure keep B01 off. Each failed ordered pair includes the last safe distance, pass type, first failing world position, reason and floor name when available. Court indices 0–5 are Relay Works, Rain Market, Lumen Clinic, Pearl Exchange, Kite Harbour and Helios Observatory. The path never splices through a building or a blocked corner. Share the first failure records for source correction.

## Only after reviewing all 30 directed pairs

~~~powershell
py -3.12 $Road @Common --out "$Ride" --report "$ReviewedFile" --reviewed-sha256 "$ReviewedDigest"
if ($LASTEXITCODE -ne 0) { throw 'No reviewed road grant' }
~~~

Use the lowercase SHA-256 of the exact file reviewed by Dot. The stager refuses partial, repeated, changed, insufficiently sampled or mismatched results. In the unchanged trial only H01RoadPlan.inl needs the new grant. Rebuild. Replace the survey flag with the **two** switches from the new additional-args.txt. Both the matching compiled grant and the matching argument are required, in addition to the H01 air gate. The default survey build, the bus switch alone, and a different H01 file cannot commission Moonbus.

Confirm the B01 bind, then use the original shared stand. F/Y calls the chooser. Tab/LB selects Moonbus and Enter/A boards. Space/X skips with the original bounded checks. B returns free. Verify actual door, seat, steering, all four wheel contacts, camera, obstructed street recovery, safe return and the single £1 Journey debit only on restored safe arrival. A bus trip grants no air stamp. Verify a subsequent £2 air trip and original profile state after save/reload. Recheck the previous world joins, controls and the unchanged H01 file. No play or launcher change follows from the survey alone.

Remove the road switches to revert to air only, or open the untouched previous project. Keep generated route tables, local approvals, native assets, profile files, reports and maps private.

