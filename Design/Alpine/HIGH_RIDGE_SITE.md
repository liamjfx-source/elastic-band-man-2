# High Ridge station survey • native measurement handoff

This tool screens ground in a **separate local QA copy** of the verified High Ridge successor. It is designed for Dot's Windows slot. It does not create a stop, place a terrain tile, change an input binding or save a level. The six-stop R48 service has its own tested standalone project. It keeps running independently of this survey. No persistent-world join has been verified.

## Native operator

Use the current local release receipt and two independent local copies of that map. The reference project remains closed. The test copy must have working UE 5.9 project binaries and the same map package, without junctions or shared map files. Use the actual current package in the receipt rather than substituting an older example. The original terrain, lifts, signs, character, shop, playable shortcuts and saves are preserved.

From the root of the reviewed source branch, set the five shell variables below to the already verified local values. The first invocation only checks input paths and map hashes. The second starts a Python commandlet in the copy when the native slot is free. The Unreal Python and Editor Scripting Utilities plugins must be available.

```powershell
$argsSite = @{
    Reference = $referenceProject
    Copy = $separateTestProject
    Level = $verifiedPackage
    MapSha256 = $verifiedMapSha256
    EngineRoot = $unreal59
}
.\Tools\Alpine\Measure-R48Site.ps1 @argsSite
.\Tools\Alpine\Measure-R48Site.ps1 @argsSite -Capture
```

Keep the local engine log and `Saved/R48/Site-<run>.json` beside the tested copy. Record the source commit, map SHA, exit code, number of lift controls, counts of supported and connected samples and candidate counts in the development register. Report a failed control, missing lift or commandlet error explicitly. Do not publish third-party data or personal paths. A nonzero native exit needs review even if a partial report exists. If the editor does not initialise collision in a commandlet, use the lead's verified isolated collision environment. Do not interpret an empty trace as free space.

## What it checks

- The 181 × 181 grid covers 180 m around the existing hire approach. The reference point comes from the [native atlas launcher](../../Tools/NativeQA/UnifiedAtlas/Play-UnifiedAtlas.ps1). Its height is a control for the measurements. No station is assigned to that point.
- A Pawn-profile floor hit and a deliberate short downward capsule contact are required there. Each usable cell then needs standing clearance. Open land additionally needs a known ground category and a free column up to 7.5 m high. A floor or path may be traversable without being a build site.
- The survey reserves [the actual atlas](../../Tools/NativeQA/UnifiedAtlas/EBMRegionalCartographyData.inl) with all ten ski runs and eight access paths, the three actual lift corridors from six actor tags and the existing hire approach. Route-specific widths receive an additional 2.05 m buffer. Lift corridors have 10.1 m clearance on each side to allow for the off-centre chairs, stations and supports.
- A candidate needs a connected route to its ramp. Each path edge must pass a Pawn capsule sweep and a supporting midpoint check. The screening limits are 12 cm of change per metre and 6 cm of midpoint deviation. The access path cannot cross the screened structure. A shortest-path conflict may conservatively reject an alternative.
- The scorer checks eight rotations at three-metre candidate spacing. It covers the 42 m deck, power and track clearance, 12 m ramp, buffer and first approach. A separate 9.5 × 6.7 m apron screen estimates whether a smaller transfer site merits inspection. It is not an approved transfer, fast travel, marker or replacement level. The height ranges of 110 cm and 44 cm are review tolerances for a prospective graded site. No grading occurs.
- The local report lists up to three spaced inspection leads per footprint, with sampled terrain relief, a traced approach, bearing, map hash and atlas hash. The report always has `placement_authorised=false` and `join_verified=false`. A zero result means the sampled candidates failed these particular screening criteria.

The survey cannot prove access through non-colliding decoration, loaded streaming boundaries or the remaining 9.39 km of line. Inspect the selected site at player height before deciding between a transfer station and a surveyed boundary connection. Do not insert the 20.16 km square over the existing world. A later approved junction must verify the full alignment, clearance and return route, slope, foundations, navigation, saves, fare ownership, combat and the existing activities.

## Portable tests

```sh
python Tests/Alpine/test_rail_site.py --pwsh pwsh
```

The tests use artificial floors, a gully, a low obstruction, missing controls, deliberately altered files and the actual 433 atlas segments for ski runs and links. They exercise a real PowerShell dry run only. Candidate coordinates generated by tests are inadmissible as placement evidence.

## Windows control result, 24 December 2026

Dot ran the independent UE 5.9 copy with map SHA-256 `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`. The long drive paths required extended local I/O. The map and all six lift controls loaded. None of the 14 short traces or seven deep traces detected the known ski-hire floor despite collision-enabled geometry. The screening stopped at its control. **This is an inconclusive survey. It says nothing about how many sites are free.** Both map hashes remained unchanged. Use a standalone game-world probe for the next measurement. Keep the commandlet for diagnosis only.

[PR #57](https://github.com/liamjfx-source/elastic-band-man-2/pull/57) contributed the Windows I/O and the diagnostic trace set in `cf48633d0fce0a7519f9212058582242b7d98b4e`. Integration commit `b848d493faf49e8255cda2e44cb597f82a50705a` targets the railway branch only. The automated no-hit case now checks every diagnostic and the mandatory refusal. Drive-local paths above 300 characters, repeated prefixing, missing drive, relative and network forms are covered.

## Standalone game measurement

After the failed editor control, use this route on the independent Windows QA copy. Run in a clean railway **source checkout** with UE 5.9 and Python 3.11 or later. Use the same `$argsSite` dictionary defined above with the current private receipt. Pass `-Python 'D:\Python311\python.exe'` if needed. The first command launches no engine and writes no files. Check the selected paths, hash and free editor slot before the second command.

```powershell
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite -Capture
```

- The reference is read only for identity and hash comparisons. Use the independent copy containing the matching Content, Config, two native targets, module source and a working editor build. Keep the original project closed. Neither folder may be linked or nested inside the other. Keep the independent copy out of Git and free of save files. If a different measurement adapter already exists, use a fresh independent copy.
- Capture adds only the three review files in `Source/ElasticBandManV2/R48SiteTrial` to the test copy's Source. It refuses to overwrite anything. Build output, UE caches, logs and receipts stay in the private QA environment. No checkout changes, game bindings, donor module edits or level writes are required. A digest covers the original module, targets, config and descriptor before and after. Both independent map hashes must match throughout.
- The launcher builds only the test target and runs UnrealEditor with the real map, `-game`, an isolated GameMode override, D3D12 and a fresh ID. The mode creates no gameplay pawn. After two seconds and at least 25 post-physics ticks, it checks the six lift controls, known hire floor, deliberate supporting capsule contact and clear standing space. It measures five rows per tick with simple ECC_Pawn collision, a 46 × 96 cm capsule (radius and half-height) and a minimum support normal Z of 0.95. It repeats the floor, contact and endpoint checks before writing results. Movable or unidentified objects cannot be construction ground. The two broad traces on a failed control are diagnostic only. The mode requests a clean exit from its own opted-in process. A timeout never terminates another session.
- Keep `Saved/R48/Runtime-<id>.*` on that machine. The private grid records numeric heights, flags and six lift positions. It contains no names, meshes or game packages. The local reader requires the complete array, edge consistency, terrain classification, query totals, one matching start and finish marker, a successful process exit and unchanged input hashes. Reused reports and mixed IDs fail. The resulting JSON uses the same twenty-one reserved routes and approach criteria as the editor probe.
- Report the exact railway SHA, Win64 build result, route count, hire support height, standing, connected and clear counts, platform and apron counts, short failure reason if any, and whether the source, config and map hashes stayed unchanged. If placement leads exist, provide the best centre, bearing, walk length and relief privately to the current railway owner for follow-up. Do not upload the private grid, game content, log or config. A survey lead still needs a walk-through and a full connection design. No shortcut points at this survey.

The portable suite compiles the production row sampler in C++17, injects missing hits, inconsistent clearance, steep steps, an obstruction and a 10 cm slot, then exercises the actual private file checks, launcher preflight and receipt reader. The synthetic coordinates have no placement value.

```sh
python Tests/Alpine/test_rail_site_runtime.py --pwsh pwsh --cxx g++
```

## Dense doorway follow-up using the same private copy

The [native survey receipt in #62](https://github.com/liamjfx-source/elastic-band-man-2/pull/62) confirms the 45-step Win64 build, six lift endpoints and a successful floor and capsule control at 2,096.59 cm. The 32,761-point survey found 17,194 standing cells and 23,282 edges. The hire point was isolated. This is a failure of the walking-access check. The original scorer correctly declined to produce a placement. A nearby group two metres north was 76.73 cm lower. Never assume that group is reachable.

Keep the same independent copy and its original three QA files, matching `Runtime-<id>.grid`, `.log` and `.seal`. No successful candidate JSON is required. Use the same five `$argsSite` values as the original check. Set `$parentId` to the 32 lower-case hexadecimal characters following Runtime- in that measurement's filename. From the new railway source checkout, first check the closed copy. Only the second command stages and launches anything.

```powershell
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite -AccessFrom $parentId
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite -AccessFrom $parentId -Capture
```

The check requires the previous unique game completion, session ID, control height, lift positions, the exact code and atlas, all original source/config digests, clean reference and independent map hashes. It protects the private results and refuses to change a file. Capture adds three new files in the independent `Source/ElasticBandManV2/R48AccessTrial` and launches its measurement-only mode. No initial pawn, project settings change or level save is requested.

The actual character class must provide the expected 38 cm radius and 90 cm half-height, floor angle and step capability. The query follows the known support, never a roof, by short vertical traces in 25 cm increments within 20 m of the origin in each direction. Each accepted step requires a midpoint, downward supporting contact and a swept body. It tests the original height and six lifts again at the end. A separate local receipt records a parent for every accepted step, plus the four first-step results, total trace counts, maximum measured walking distance, coincident grid cells, height and gradient exclusions and connected count. These records stay private.

The wider exploratory envelope (up to 15 cm per 25 cm, static surfaces, normal Z at least 0.85) can identify a steep ramp, obstacle or abrupt drop near the entrance. The site graph still admits **only paths at or below 12%**, and only if they reach an original standing cell within 0.51 cm vertically, without crossing the ski/lift reservations. The full route to the platform ramp must keep clear of the proposed footprint. All construction ground decisions still use the original larger 46 × 96 cm capsule, vertical sweep and land classification. A transit-only cell can never gain building clearance in this pass. A conservative shortest path can miss a gentler detour.

Report first-step failures, reachable count, coincident and eligible counts, excluded steep samples, connected and clear counts, and any scored footprints. A blocked access result still leaves `Saved/R48/Access-<id>.json` for diagnosis. With fewer than 25 accessible cells the command returns failure and skips scoring. This remains an inspection, with no performed or authorised placement. The next physical test needs the actual player at the entrance and a walk in both directions.

```sh
python Tests/Alpine/test_rail_site.py --pwsh pwsh
python Tests/Alpine/test_rail_site_runtime.py --pwsh pwsh
python Tests/Alpine/test_rail_access.py --pwsh pwsh
```

## Inspect an existing walk out from under a lift

The [second native result in #64](https://github.com/liamjfx-source/elastic-band-man-2/pull/64) records 20,165 fine-grid points reached by sweeps and 953 contacts with the main survey. Every contact had a reservation somewhere in its measured approach. The original access result remains refused. That finding does not establish which cells were under a reservation, or that a person could walk the route both ways.

Use the same private independent copy with both original adapters, grids, logs and seals, the refused Access JSON and unchanged map. Set `$accessId` to the 32 hexadecimal characters after Access- in the second receipt. This reads both original measurements offline. No builds or launches. A single new numeric file `Saved/R48/Transit-<accessId>.json` stays in the test copy. The command refuses to overwrite it.

```powershell
python -I -B .\Tools\Alpine\transit_site.py -Reference $argsSite.Reference -Copy $argsSite.Copy -Level $argsSite.Level -MapSha256 $argsSite.MapSha256 -AccessFrom $parentId -AccessId $accessId
```

The review reconstructs the previous decision and checks it against the saved receipt. At the doorway, only exit from a lift reserve already surrounding the standing control is considered. No entrance onto a piste or ski link is allowed. The checks at each measured centre and halfway point reject entering a new zone or returning to a zone after leaving it. Only an exterior tie at matching height can continue on the original wider graph, which excludes all 21 corridors. Every construction cell still needs the original terrain and clearance checks, including the full ski-hire reservation. A successful inspection never grants permission to build or regrade.

Report the control reservations, outside ties, smallest peak step, connected and clear counts, footprint counts and any best centre, grade, bearing, relief and walking distance privately. Inspect gentle routes first. A separate steeper result is for diagnosing a doorstep only. It may not be used as a verified route. Keep individual point data, logs and all private project content local. Next, test any shortlisted route in both directions with the actual walking character, check live lift clearances and sight lines, and verify the entire footprint and onward railway before proposing a join.

## Check the existing walk both ways with the EBM character

The [native follow-up in #65](https://github.com/liamjfx-source/elastic-band-man-2/pull/65) found 634 outside ties after leaving the Village lift reservation. Every path had at least one step over the 12% limit. No platform passed. Three possible transfer aprons can be inspected separately. This is a movement test of existing ground. Even a successful return walk cannot declare the route accessible or connect two maps.

The same closed disposable site copy must still hold the two previous sets of verified QA files, sessions, and offline Transit result. Use the IDs and arguments above. No live build, save, map edit or external control input is needed. With the original reference closed, first verify the path and then run only in the free Windows UE 5.9 slot.

```powershell
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite -AccessFrom $parentId -WalkFrom $accessId -Apron 1 -DiagnosticGrade
.\Tools\Alpine\Measure-R48Runtime.ps1 @argsSite -AccessFrom $parentId -WalkFrom $accessId -Apron 1 -DiagnosticGrade -Capture
```

`-DiagnosticGrade` selects only the separate steep diagnostic list. It never broadens the original station graph. If additional scrutiny is needed, repeat using a different `-Apron` index present in that list. Omit the switch for a gentle inspection if one exists. All earlier receipts are rechecked and the Transit result reconstructed before selection. Only three new source files under R48WalkTrial are staged for this test. They stay in the private copy with the new Walk receipts.

The transient GameMode verifies the six lift positions. It spawns the existing AEBMCharacter once at the measured control with an ordinary 2.15 cm walking gap. It checks collision, possession and the actual movement component. The only walking commands are normal analogue movement inputs. The character has to reach the measured point outside the proposed footprint, stop on the ground, turn back, retrace every segment and come to rest at the original control. A missing floor, input lock, unacceptable deviation, discontinuity or timeout fails the test. No jump, direct position correction, step setting, lift interaction, change in collision, world-fall reset or actor attachment is used.

Record the exact SHA, build, number of points, measured length, out-and-back travel, peak horizontal drift and height error, duration and zero world-fall markers. On failure report the first reason, waypoint and direction along with the original map and source integrity checks. The route files and logs remain local. Use the outcome to inspect the existing access, never to authorise construction. The QA GameMode does not replace the normal game or simulate its complete live traffic.

Portable verification exercises the controller at twelve update rates with injected faults, then replays the real guard against synthetic measurements.

```sh
g++ -std=c++17 -O2 -Werror -Wall -Wextra -Wpedantic -fno-rtti -fno-exceptions -ITools/Alpine/WalkTrial Tests/Alpine/test_rail_walk.cpp -o /tmp/r48-walk
/tmp/r48-walk
python Tests/Alpine/test_rail_walk.py --pwsh pwsh
```

## Separate two-way transfer trial

For the optional free level transfer between High Ridge and Zermatt GGB, use the [combined private test](CONNECTION.md) after both individual trials. It requires a fresh output directory and an intact two-way walk receipt. Original projects and existing launch targets remain unchanged.
