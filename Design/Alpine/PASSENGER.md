# R48 passenger trial • UE 5.9

## Detailed desktop candidate

Use [POLARIS 3091](POLARIS.md) from Git LFS. For the detailed version use `git lfs pull --include="Art/Alpine/Train/*"`, then add `--polaris` to the packaging command below. Extract **R48-POLARIS-Trial.zip** in its own new directory. The inner folder name is still R48-Train-Trial. The launcher selects the detailed stock automatically. For the optional finish pass, run `.\Run-R48.ps1 -Mode Materials` after Verify and before the two native tests. To compare the proxy in the same trial, add `-Stock Light` to any of the game modes. See [operating model and test procedure](OPERATING_STOCK.md).

## Native slot

Use a clean copy at the nominated V2-023A revision. Keep the live editor, production maps, launcher, wallet and existing gameplay intact. This isolated standalone trial uses only approved public source, survey data and engine components. The Windows build requires UE 5.9, Visual Studio's Unreal Win64 toolchain and the built-in ProceduralMeshComponent plugin.

For an extracted source project, follow [START-HERE](../../Tools/Alpine/NativeTrial/START-HERE.md). A clean project can also be reproduced directly from the repository. With Python 3.11 or newer and NumPy, Pillow and SciPy installed, run from the repository root. Use an empty output path outside the worktree.

```powershell
$test = Join-Path $env:TEMP ("EBM-R48-" + [guid]::NewGuid().ToString('N'))
python Tools/Alpine/rail_bed.py "$test/Passenger"
python Tools/Alpine/trial_surface.py "$test/Passenger"
python Tools/Alpine/package_rail.py "$test/Passenger" "$test"
Expand-Archive "$test/R48-Train-Trial.zip" -DestinationPath "$test/Extracted"
Set-Location "$test/Extracted/R48-Train-Trial"
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Ride
```

Check each command before continuing. Install dependencies in a separate environment if necessary. Use an isolated machine or a coordinated free slot. Add `-EngineRoot 'D:\UE_5.9'` for a nonstandard engine path. Record the source SHA, build receipt and native runtime logs in the handover. Name the gameplay screenshot and clip after the tested SHA. Review logs for private paths before any publication. A source archive is not a compiled game.

## What this exercises

- The same C++ train in [AlpineRun.h](../../Source/ElasticBandManV2/AlpineRail/AlpineRun.h) supplies all six stops, timed doors, acceleration, fare, reversal and the skip feature. The [actor, mode, controller and HUD](../../Source/ElasticBandManV2/AlpineRail/EBMGornergratRail.cpp) add collision, reversible movement handoff, seated and exterior cameras, keyboard, controller and clickable panel.
- The first-person test character starts by the platform door at Zermatt GGB. Use Q to wait if the departure has left, E to board, C for the cameras and K for a short ride. On a normal journey, boarding costs £2 from an isolated £12 trial purse. E cancels and refunds before departure. It also lets you leave early at an open station. A blocked landing holds the train. Both the target and the return journey are selectable.
- The project starts `/Engine/Maps/Entry` with a game-mode URL override and `-EBMRailBench`. The generated trial module alone defines `EBM_RAIL_TRIAL`. It adds ten elevation and slope finishes, atmosphere and a surface matching the operating corridor. Wheel and pinion shapes on the lightweight train are static. The detailed train has independent axle, pinion, overhead contact and bogie motion. The six platform assemblies are deliberate game approximations.
- `Smoke` checks six physical landing sites and both directions by skipping the remaining journey after motion begins. `RoundTrip` runs occupied service at 60×. Only the latter should emit ten ordered door-open events. Both runs demand correct balances, two moving exit refusals, four camera checks per direction (five in the private character candidate), final collision, character tick, movement mode and camera restoration. The launcher rejects errors and inconsistent or missing event sequences. A manual ride remains necessary for player input, lighting, rendering, performance and visual collision.

## Native visual evidence

Run `.\Run-R48.ps1 -Mode Views -Cabin Original` and then `.\Run-R48.ps1 -Mode Views -Cabin Aisle` in a freshly built detailed trial with both materials. Check one command completed before starting another. Use `-Mode Views -Stock Light` for a proxy comparison. The Windows script must be in the extracted project. Capture identifiers are generated locally, never supplied as arbitrary paths. Each run writes only to a new directory under the trial's `Saved/R48/Views`.

An initial Zermatt view precedes one normal ticket purchase. The QA mode advances the ordinary occupied timetable to each sample. It holds the train's time during exposure and leaves rendering running. It requests a non-HDR game viewport PNG after at least 28 frames and 1.8 seconds per view. No editor or desktop capture is involved. The final view verifies that walking, collision and the player's camera have returned at Gornergrat. The menu, Steam overlay and desktop are outside the test. Inspect every frame locally before considering any release. In particular keep the private hero images local.

| Frames | What to inspect |
| --- | --- |
| 01 and 10 | Zermatt entrance and Gornergrat landing with the normal player view. Compare seat and ceiling clipping, fare, signage and door alignment. |
| 02 and 05 | The aisle in the open and in the first covered stretch. Look for overexposure, light leakage and dark seats. |
| 03 | Opposite window on the public trial. Across the aisle at the seated player in the private copy. |
| 04 and 06 | The two middle platforms at Findelbach and Riffelalp. Check glass, sill, elevation changes and pole clearance. |
| 07 and 08 | External orbit at Riffelberg and Rotenboden. A collision fallback replacing the test view fails capture. |
| 09 | Panned seat above Rotenboden. Same train position and aim as frame 560 of the 24 Hz C++ departure export with `--camera window --turn 21 --look 9`. |

The checker demands the ordered events, correct mode, one ticket, five arrivals, ten unique PNG files and consistent dimensions. It checks file signatures, endpoints, sizes and hashes. It cannot establish image quality. Wrong images with otherwise valid file structures still require human rejection. The accelerated exposures cannot establish player input response or continuous performance. For reversals and all ticket combinations continue to use the other scripted checks. For continuous timing and visual judgement use Ride. Keep the revision, original logs and captures together.

## Surface and delivery tests

The working line uses the [graded terrain](rail_bed.json). Keep the original survey for reference. The operating mesh retains every 5 m vertex within the 130 m corridor, then changes to 15 m, 35 m and 80 m spacing with additional summit sampling. It uses a single triangulation. The reference surface is 249,966 vertices, 498,922 triangles and 1,008 outer edges. SHA-256 for the reference .r48 is `ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25`. Solver, compression and line-ending versions can affect generated bytes. Revalidate any changed output. All positions are relative to the survey datum. No automatic production offset is authorised.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial \
  Tests/Alpine/test_rail_surface.cpp -o /tmp/r48-mesh
/tmp/r48-mesh /absolute/path/Passenger/R48Ground.r48
python Tests/Alpine/test_rail_delivery.py /absolute/path/Passenger --pwsh pwsh
```

The PowerShell test executes Verify and the separate log parser with temporary labelled fixtures. It never opens Unreal. Its results cannot substitute for a Windows build, an engine log or player footage. The original proxy-only source ZIP at commit `e1e6fea30a0da532ffc15da0fe3c5b4cdd1bcf99` produced on Linux has 33 files, 5,333,016 bytes and SHA-256 `118c0ef8686f202370fe01b90da65c9c4988f2fc742293e681024d3c3cb6dfb6`.

## Integration boundary

The full module can opt into the mode only in the isolated level `/Game/Alpine/Survey/L_R48_Passenger_01` with `?game=/Script/ElasticBandManV2.EBMGornergratMode`. Build that new level with the graded 4033² Landscape at the original survey transform. The standalone surface loader and test pawn are excluded from full-module builds. The full module resolves the existing EBMCharacter and fails closed if the class is absent. `-EBMRailUseWallet` is a separate opt-in for testing the character's integer Money property in a disposable full-project copy. Do not enable until progression and save ownership have been reviewed.

The mode checks single-player authority and exact map names. The isolated Windows launcher uses Game mode, not PIE clones with renamed packages. The production world, existing character, controllers, economy and launch defaults are unchanged. Do not merge a new world placement without native checks of save, combat state, streamed terrain, camera, ramps, moving collision, frame time and an agreed junction to the existing terrain. To roll back the standalone test, close its window. No production files need restoring.

Read [source credits and data licences](SOURCES.md), [rail profile](PROFILE.md), [timetable](SERVICE.md), [coach](COACH.md) and [civil works](STRUCTURES.md).
