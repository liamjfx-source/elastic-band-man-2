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
