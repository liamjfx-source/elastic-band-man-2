# High Ridge to Zermatt GGB and back

Use this only in a new private copy on the authorised Windows QA machine. [Walk report #67](https://github.com/liamjfx-source/elastic-band-man-2/pull/67) establishes two existing paths that the native player can walk. Both are steep. No station site, continuous terrain join, accessible path, live launch or permanent placement has been approved. The ski area in this copy runs a walking and transfer GameMode. No working ski hire, shop, lift service or shared economy is implied.

## Reproduce on UE 5.9

Keep the original game, its shortcuts and all successful trials intact. Start in a clean checkout of the exact nominated railway source revision. Reuse the read-only Classic Coil donor `$source`, Passenger directory in `$work` and optional `$seatClip` from [the character trial](COIL_TRIAL.md). Reuse the five local `$argsSite` values from [the measurement](HIGH_RIDGE_SITE.md). The closed measurement copy must still contain the original runtime, dense access and two-way walk logs, seals, paths and adapters. Use the actual ID that passed on this copy.

Below, `$walk` selects the 110-point, 40.10 m first approach. Its steepest measured step is 28.76%. The direct gate avoids this walk entirely. If the train pose has passed its own separate checks, use the commented pair of arguments together. The default uses the existing lift animation. Check exit codes before each next step. The first Python call reads and validates only. It reports the number of files and storage needed before the stage operation. Allow additional space for an Unreal build.

```powershell
$walk = 'd13d6082be214492b4cd08d91b0ccde7'
$out = Join-Path $work 'CoilConnect'
$job = @('Tools/Alpine/transfer_candidate.py', $source, "$work/Passenger", $out,
    '--reference', $argsSite.Reference, '--copy', $argsSite.Copy, '--level', $argsSite.Level,
    '--map-sha256', $argsSite.MapSha256, '--walk', $walk)
$run = @{EngineRoot=$argsSite.EngineRoot}
$pose = @{Pose='Original'}
# $job += @('--seat', $seatClip)
# $pose.Pose = 'Train'
python @job
python @job --stage
Push-Location $out
.\Run-R48.ps1 @run @pose -Mode Verify
.\Run-R48.ps1 @run -Mode Materials
.\Run-R48.ps1 @run @pose -Mode Verify
.\Run-R48.ps1 @run @pose -Mode ConnectionTest -Approach Direct -Finish Snow
.\Run-R48.ps1 @run @pose -Mode ConnectionTest -Approach Walk -Finish Snow
.\Run-R48.ps1 @run @pose -Mode Verify
Pop-Location
```

The transfer tool recomputes the walk receipt and its parents, checks the two map digests and copies one local map with its loose runtime packages in a fresh private trial. The reference, measurement and donor projects remain read-only. Existing saved games, launchers, raw art, unrelated private configuration, development collections and other levels are excluded. Only collision profiles, engine name redirects and the enabled flags of the three known editor plugins carry over from the measured game configuration. Use a short local drive path for the new project and PowerShell 7 for long asset names. Keep the resulting project, receipts, captures and all raw logs on the authorised machine. Do not put the folder in Git or upload it. If a package, class or map is missing, record the exact failing stage and stop this candidate. Do not save the map to fix a missing reference.

To include the [existing atlas and measured R48 entrances](ATLAS.md), add `$job += @('--atlas')` before the dry run. This optional variant checks the donor against #33. The ordinary connection has no extra atlas dependency.

## Acceptance

Each script launches a separate process and must report both a train pass and a High Ridge return pass. In Direct, the character leaves from hire and returns there with zero walking recorded. In Walk, actual movement input must take the character to the exterior end and back. No intermediate placement or shortcut around a blocked segment is allowed. Both require the same six lift controls before departure and after return, a new supported character at each arrival, two £2 tickets, ten railway calls using the skip test, restored collision, camera and character, and a balance of £8 on return. A missing travel marker, a world fall, a load failure or a changed map invalidates the run. This does not test the full 33-minute journey time. Use the separate Timetable test for that.

Record commit, map and walk IDs, launcher options, build results, walking distance, six travel markers, event counts, any warnings and unchanged source and destination digests. The expected original and candidate map SHA-256 for this measurement is `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`. For the alternative approach use another fresh destination and the separate 146-point walk receipt `d505565767a54b20b620811aaec11e34`.

## Play

After passing the checks, run `.\Run-R48.ps1 @run @pose -Mode Connection -Finish Snow` in the new folder. Start at hire. Press **T** or gamepad **B** to go directly to Zermatt. Alternatively, follow the arrow to the outer entrance and use the same button there. Walk with WASD or left stick. Right mouse or right stick turns the camera. The wheel zooms. R or D-pad up reverses the route guide.

At Zermatt choose a station with left/right, use Q to wait, E to board or leave at a stop, C for the cameras and K to skip. The last £2 is protected for a trip back to Zermatt. After stepping off at Zermatt, press **T** or **B**, or click the return button. You will load the same entrance you used. The transfer is free. The £12 starting purse stays in memory across level changes until the process exits. The real player's wallet and save slot are excluded.

## Portable regression

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/WalkTrial -ITools/Alpine/TransferTrial Tests/Alpine/test_rail_transfer.cpp -o /tmp/r48-transfer
/tmp/r48-transfer
python Tests/Alpine/test_rail_transfer.py ../Passenger --pwsh pwsh
```

The C++ tests use the actual railway fare and service logic. The Python checks use synthetic measurement and character files, a real public Passenger cache and PowerShell. They establish staging and evidence checks only. They cannot establish that Unreal has loaded the level or that manual controls work.

## Cold start retest

On revision `dfbaa077ec5fd007aeb0f9b08fcfea9ccdcf6829` Dot's first Direct attempt compiled 49 of 49 actions and passed the staging and material checks. It stopped at the first landing, frame 26. The previous wall timer began before loading the pawn. The first post-spawn sample had already exceeded its 15 seconds. Neither transfer nor a fare was exercised. The result is inconclusive for the floor. Preserve that log and the independent working builds.

Use the same original receipts, a new short output directory and the exact revised source. Check the memory headroom and use a free slot with no concurrent Unreal asset work. Direct goes first. Record the `EBM_R48_POSSESSED` startup seconds and the new `EBM_R48_LANDING` records on each side. Startup and possession have a separate 240 second wall limit. After possession the floor check allows 15 seconds of active ticks, each counted up to 0.25 seconds, with a 150 second hard wall bound. It requires the same five consecutive grounded frames, possession, camera, collision, tick, walkable non-penetrating floor, visible Coil, correct gate and speed no higher than 2 cm/s. A failed possession or missing character cannot trigger a second spawn. On failure retain the first and last diagnostic. Never force the character into a floor or remove any support check.

## Returning to the railway within a session

In a new connected candidate containing this change, the train and the test balance survive repeat transfers. At first entry a train is ready at Zermatt. After any transfer back, the unoccupied train keeps its current position, velocity, direction, remaining dwell or door motion and cumulative number of calls. On the next visit, Q still brings the next suitable service. The village panel shows the trial balance and the next boarding time. The small ticket panel preference follows the player.

Only time actually spent playing after the gate landing advances the service. The transfer, asset load, incoming grounding checks and pause menu consume no timetable time. The game instance holds numeric state in memory. It carries no live passenger, actor, character asset, outstanding ticket, save slot or substitute fare balance through a load. Closing the game ends the session. The original #71 shortcut retains its original behaviour.

### Three paid returns

After the Direct and Walk tests, check the repeated connection in a separate process. This requires a new private connected candidate with the new launcher. Use the same engine and pose arguments as the first run.

```powershell
.\Run-R48.ps1 @run @pose -Mode ConnectionLoop -Finish Snow
.\Run-R48.ps1 @run @pose -Mode Verify
```

Expect a single process with three transfers from hire and three returns to hire. The test spends at least 30 seconds of actual game ticks in the village after the first two visits. The train must have left Zermatt by each re-entry. The receipt independently calculates the position, speed and next boarding time from the last terminal dwell, elapsed village time, 12-second ramp and track length. On every return the display switches size and the next visit checks the retained preference. At £2 per ticket the expected balances at hire are £8, £4 and £0.

The procedure uses Q and skips on six paid legs. Ten calls occur during each pair of rides and ten during each of two waits for the empty train to return. Look for 50 total calls, 14 travel markers, 72 rail events on a fitted Snow candidate or 75 with Signals, seven grounded player arrivals, unchanged map digest, no world fall and a normal exit. The first two visit intervals test continuity across map loads. They cannot establish real-time running over the whole line.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/WalkTrial -ITools/Alpine/TransferTrial Tests/Alpine/test_rail_transfer.cpp -o /tmp/r48-link
/tmp/r48-link
python3 Tests/Alpine/test_rail_transfer.py ../Passenger --pwsh pwsh
```

The portable comparison transfers at 16,033 quarter-second samples across the 4,008-second cycle, adding zero, 30 or 999.625 seconds in the village. It compares the returning service with a second running clock and checks the displayed time against the ordinary ticket quote. The Python suite uses synthetic logs and a mock private map.

The centreline survey includes about 32.65 m of track before the first station to accommodate the vehicle. The train uses this full path for geometry. The chart and transfer log report distances from the Zermatt stop. Run `/tmp/r48-link --loop-readings` to see three transfers with six actual service purchases on the host. The first visit must read 0.00 cm. The two further visits at 30.009 and 39.502 seconds after landing read 351.79 cm and 4,330.90 cm with test dwell set to 23.4 seconds. The Python test compares the nine lines to independent calculations and checks that the acceptance script rejects an arrival measured from the outer track end. Native frame timings will vary.

## Walk to the High Ridge exit

On new connected copies the Zermatt sign facing the platform reads **High Ridge / Exit**. Transfer straight from a marked door as before, or walk to the right of door A as you face the train, then turn away from the tracks and follow the ramp between the handrails. Stop on level ground about 1.8 m past the lower ends. The transfer appears on both the full and compact panels. Press T, gamepad B or the transfer button to return to the same village entrance for free. Close the map first. Home recovers to the platform.

A request checks possession, collision, ordinary walking, floor support, station and current feet position again. Neither the incline nor any other stop permits transfer. The terrain trigger cannot sell tickets. The standalone trial and the existing desktop tests retain their own entry and return behaviour.

For the new private candidate only, follow the usual Direct and Walk checks with the exit variant. Use each call in a fresh process and check its exit status.

```powershell
.\Run-R48.ps1 @run @pose -Mode ConnectionExit -Approach Direct -Finish Snow
.\Run-R48.ps1 @run @pose -Mode ConnectionExit -Approach Walk -Finish Snow
.\Run-R48.ps1 @run @pose -Mode Verify
```

The normal two-ticket return runs first. From Zermatt A the game then uses movement input to cover 23.90–25.10 m, including the ramp, without pausing the service. The incline must reject a transfer and the terrain must offer only the free return, with no waiting or ticket buttons. The probe presses and releases the actual panel item. Require a single `EBM_R48_EXIT_LAND` between train PASS and the BACK event, six travel markers, £8 on arrival, the unchanged village map and a clean exit. The separate village walking figure excludes this station walk. Terrain samples must stay within 9 cm of the route surface. The portable ramp model and synthetic acceptance checks alone cannot verify Unreal movement or UI dispatch.

## High Ridge pointer controls

New candidates have a gold transfer button wherever T or B works. Click it or tap it once and release without dragging. The separate Map button opens the [village chart](ATLAS.md) in the optional `--atlas` build, including away from the two gates. Closing the chart consumes the input. The next transfer always requires a fresh action. Keyboard and controller commands still work independently. These controls cover the panel only. Free walking still needs movement input.

The HUD and pointer share one scaled rectangle for each action. Each press needs a recent, visible panel with the same viewport, gate and map availability on release. An interrupted press, second finger, mouse look, drag, loss of focus or stale view cancels it. Both the hit test and the level transfer check the current gate. No ticket is bought when using the gold button.

In the updated ConnectionExit check, require exactly one `EBM_R48_CARD` between the first village landing and departure. Direct supplies simulated mouse samples at hire and Walk supplies simulated touch samples outside. The probe first drags off the target threshold, then releases a new tap against the drawn card. Reject a charge or a transfer on the drag. This tests in-process panel handling without moving the computer’s mouse. Check actual mouse and touchscreen controls on their respective devices before advertising support.
