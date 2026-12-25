# Meridian Passage | H01 Skylark

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source for the separate transport trial. Release the six-stop passenger taxi only after Dot's native acceptance. Existing H01, M02, Zermatt, shared atlas, lighting, normal launchers and saves stay untouched. No Skyrail service exists in the audited source. Light Rail Road is a street. Leave Moonbus, free driving, lifts and ambient traffic off.

## Short route for the existing trial

Start with the private H01 candidate from #201. Retain the accepted #202 witness separately with its test switch off. T01 and B01 are already imported per Dot's 14:31 receipt. Do not import them twice. Use Git for Windows, Python 3.11+ and the clone containing the five original commits below. The output must be an unused sibling of the project and source tree. Run from this PR root or use the absolute path to its prepare.py.

~~~powershell
$Passage = "$Here/Tools/MeridianPassage/prepare.py"
$Inputs = @('--content', "$Trial/Content", '--manifest', "$M02/manifest.json")
py -3.12 $Passage @Inputs --repo "$Clone" --out "$Fresh"
if ($LASTEXITCODE -ne 0) { throw 'Passage source stage stopped' }
~~~

1. Copy the **additive** folders from `$Fresh/Source/ElasticBandManV2` into the isolated project. They are MeridianPassage, MeridianTaxi, MeridianJoin (fare pair only), CityBus and SkyWays. If an earlier staged version is present compare and reconcile it first. Never copy the public EBMWorld, the old city/car host, or a second copy of a class. Keep the private H01Plan.inl, receipt, maps, clips and package files out of Git. The stager reads the original service subset directly from the immutable M02 manifest. It does not need an extra service JSON, a placed host or a map save.
2. Insert [H01.inc](../../Tools/MeridianPassage/H01.inc) once at the specified native sites. Keep the existing donor's menu and real hit priorities. In a renamed bridge use the actual controller reference for both busy predicates. The mounted passenger deliberately fails the on-foot test. Route its camera, skip and free return anyway. Retain #114 LT+Y and the current menu, field, mobility and held-input guards. Suppress save/load, dev travel, adventure transactions and a second mount while Captured. Keep the full original GamepadInteract and existing direct hits ahead of the Y fallback. F is offered only beside a free stand.
3. Apply the staged original `Tools/CityBus/with_148.patch` **once** to the trial's existing joined HomeKeys and GoodTurn sources. It defers business mutations until after the trip and clears both sign margins. If already present, retain it. For a revised donor preserve those two changes at their original sites. Do not apply the upstream city host patches. Keep the current Journey, Adventure Book, clock, Classic Coil, Ski and character code. UE 5.9 module dependencies include Core, CoreUObject, Engine, Json and InputCore.
4. Build the isolated Development Editor target with UHT. Use the existing named adventure path, a disposable profile and the same H01 gameplay arguments. Obtain the two additional arguments from the read-only gate immediately before each trial launch. Abort on any failure. Never add them to the live launcher as part of this source handoff.

~~~powershell
$Ticket = py -3.12 $Passage @Inputs --air-args
if ($LASTEXITCODE -ne 0 -or -not $Ticket) { throw 'No H01 passenger launch' }
$Extra = $Ticket.Trim().Split(' ')
~~~

Append the two elements of `$Extra` to the existing isolated argument list (including `-EBMJourneys`). This produces `-EBMMeridianTaxis -EBMH01Air=8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50`. Do not set `bSiteReleased`. Omit `-EBMMeridianBus`, `-EBMMeridianTransportClearance`, `-EBMSkyWays` and all general city switches for the first ride. SkyWays is optional for stop addresses and selected flight signals only. Import the original staged Tools/SkyWays/import_editor.py into its fresh A01 root once before choosing that flag. Density stays zero. No extra traffic or roads are commissioned.

## Why H01 is separate

[Dot's #202 witness](https://github.com/liamjfx-source/elastic-band-man-2/blob/56082056c834a9ff7dc1e0c3ca9fe8603876c62a/Design/MeridianTransportNative/H01_CLEARANCE.md) covers 12 bays and 30 primary directed routes. The original M02 manifest is `9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b`. It supplies design coordinates only. The offline gate hashes both files. The runtime checks package, file size, exact H01 landmark identities, E1 cells, shop and room counts, fixture and P02 counts, one actual 8,082-mount light datum at (135600, -27800, 0) cm and yaw −90°. It rejects an existing service actor. The light rig supplies a transform and lifetime only. No light, day cycle or map state is written.

A local standalone named adventure receives one transient cab after the original #109 parser matches all six #202 primary poses within 0.5 cm and passes the three clip checks. All 30 original collision routes are queried before returning to input. Keep the actual 38 × 90 cm hero capsule, 341 × 341 × 141 cm sweep half extents, Pawn and Vehicle channels, 43,800 cm altitude and full boarding, crossing and exit checks. A failure closes this world session. Resolve any logged obstruction before relaunching. This covers the original six forecourts only. There is no inference about roofs, approach seams, the helix, the road graph or other services.

## Native release evidence for Dot

- Look for six `H01 PASSAGE` stand and callFoot logs and `directions=30`. Reach a stand on foot, stop at the indicated callFoot beside its sign and use F, Y or the on-screen control. Left/right or D-pad selects one of the other five stops. Enter/A flies, Space/X skips with the same checks and price, Backspace/B cancels or returns free. Right-drag or right stick orbits. Confirm on-foot and riding UI priorities and neutral release. No second possession.
- Check normal and skipped travel, all six pairs of entry and exit locations including real walking access, blocked exit and recovery, camera, held inputs, interruption, return, two fast presses, insufficient funds and save/load exclusion. Board, Ride and Exit require the approved #115 no-root-motion 1.1 / 3.6 / 1.2 second clips and the 47-bone mesh. Observe actual seated fit. Confirm original pawn, tick, visibility, collision, view, controls, inventory and other regions after alighting.
- Observe exactly £2 through #141 FFare and one Journey FChange after a verified safe dismount. The original session, revision, balance and pawn must still match. No charge on failure or return. Demonstrate paid balance after a normal save and cold reload on the disposable profile. Confirm no change to personal saves or H01 hash. A verified passenger trip remains Dot's evidence to collect.
- Roll back by omitting both arguments and reopening the untouched H01 candidate. The old M02 service installer, general traffic, car, vending, Skyrail and bus remain unavailable.

## Exact source ledger

| Original | Commit | Reuse |
| --- | --- | --- |
| #104 | `3843b8a736fe376f4d3a74446e413ceb8fd020ef` | Forms, material artist, original vehicle models and road row |
| #109 | `6e2c477a152d8bce89bbf6c30072635d423118d1` | T01, cabin, passenger states, collision and panel |
| #141 | `22e83c98a3ea5ffcfbbf5ef25cc748d564bb4c0c` | Taxi module hunks, fare transaction, adapted controller priorities |
| #150 | `2bb24e85f4316765373ffd533224f7689410ad32` | Shared cab variant, deferred income, inactive bus implementation |
| #181 | `19129bb89e313556ddf61e5806ea93193f8d4b1d` | Optional visual signs after #150 |
| #201 | `88e0ed60ba863838ff4a3c159b6343bc530ef5c6` | Native H01 base |
| #202 | `56082056c834a9ff7dc1e0c3ca9fe8603876c62a` | Directed corridor and primary-stand witness, recorded in STAGE.json |

[STAGE.json](../../Tools/MeridianPassage/STAGE.json) pins UTF-8 LF contents, joined sources and final module hashes. [H01.patch](../../Tools/MeridianPassage/H01.patch) is already composed by the stager. Never apply it a second time.

