# R48 • Zermatt to Gornergrat

This is the self-contained Unreal Engine 5.9 C++ source trial. It runs in its own game window using UnrealEditor on Windows. The normal Elastic Band Man project, saved games, launcher and main map are never opened. No paid assets or installed project folders are required. A UE 5.9 install with Win64 C++ build tools is required.

## First launch

Extract the complete folder to a short local path. Use the next free native slot. In PowerShell in this folder run the following commands in order. The scripted tests exit their own test window. Ride leaves the play window open.

```powershell
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Ride
```

If Unreal is in a custom location, append `-EngineRoot 'D:\UE_5.9'` with the actual engine root. The script recognises UE_5_9_ROOT and the normal Epic install. It preserves an occupied editor slot. The first build can take longer while the engine compiles shaders. The script checks the file manifest and builds only this project. Keep the UE log and build log in Saved/Logs. A failure is a trial failure. Never replace an existing level or private source with the contents of this folder.

## Travel at five times speed

Add `-Fast5` to a manual Ride or Connection launch in this version. Leave it off for ordinary speed. For example, run `.\Run-R48.ps1 -Mode Ride -Fast5` in the isolated project. Keep the same station names, stops, prices and doors. Only the time between door closure and reopening is shortened. Look for **5x** on the full panel and map. The speedometer reports the uncompressed train speed. The ticket time and the countdown are in player time.

Compare Zermatt GGB to Gornergrat. Expect **07:37** on the ticket before boarding. A fresh terminal stop adds up to 24 seconds before closing. Allow 15 seconds with open doors at each intermediate stop and 1.6 seconds per door stroke. The `EBM_R48_FAST5` line in a manual log should show `travel=5 doors=1 ride_seconds=456.800`. Check the approach, doors and real arrival with a stopwatch in both directions. A manual journey can take longer if doors are obstructed or the game pauses. Use the normal launch for the Timetable acceptance test.

## Detailed train

The detailed R48-POLARIS-Trial package selects unit 3091 automatically. The simpler R48-Train-Trial package uses instanced shapes. You can also select `-Stock Light` in the detailed package for comparison. Keep each extracted project in its own directory.

For a finished desktop test, run `.\Run-R48.ps1 -Mode Materials` once on a clean detailed copy after Verify. This optional editor commandlet requires the Unreal Python and Editor Scripting Utilities plugins. It creates the two stock finishes inside Content/RailTrial/Finishes. The scenic package also generates its slope material here. The dedicated script refuses to overwrite existing finishes. With this step omitted, the detail model uses solid tint colours and clear window openings. Partial generation requires a fresh extracted copy for the detailed test. The verified live project is never required.

The detailed train includes two articulating cars, independently turning running gear, rolling wheels, driven and brake rack gears, roof contacts, cabin lighting and a moving buffer of rack teeth. A short window of individual teeth is drawn around the train. The underlying track is permanent. Check that the motion, glass, lighting and frame rate are acceptable at platform level and at both ends of the route. Verify the log says `unit=3091 groups=27` for the detailed train. With finishes it must also say `faces=329224 glass=1 paint=1`.

For POLARIS the default Aisle lighting changes smoothly as each section enters or leaves a covered track. Add `-Cabin Original` for the former six-lamp interior. Use a separate launch at the same camera and finish settings for a meaningful comparison. Light stock has no onboard lamps.

## Optional woodland

The separate R48-Scenic-Trial archive uses the woodland by default with POLARIS. Run with `-Scenery Open` to remove it for comparison. The Materials command adds a third finish to the scenic package, blending snow, rock, woodland floor and pasture over the fitted surface. The optional woodland run captures more skylight above the mountains. Compare the train shadows and the tunnel with the same cabin and camera. Light stock selects Open. The other archives contain the open route only. With the woodland enabled, the test log must confirm 13,313 trees in six variants and 13,313 trunk proxies. See Provenance/WOODLAND.md for details.

## Take the train

Start on the Zermatt GGB platform. The destination defaults to Gornergrat. Click a named stop to select it, or use the left and right arrows. The ride time starts when the doors begin closing. The countdown on the platform tells you when the next suitable train will open here or how much time you have to board. Press **E** to pay and board when doors are open. If the train has gone, press **Q** to wait for the train travelling in the right direction. **C** changes between window, opposite side, exterior and aisle views. **K** advances to your selected station. You can also ride continuously and use **E** at any intermediate stop to leave early. At the selected station the train waits until the landing is clear, then puts you back on the platform. The return destination defaults to where you boarded.

| Action | Desktop | Gamepad |
| --- | --- | --- |
| Choose a destination | Left and right arrows | D-pad left and right |
| Wait for the matching departure | Q | D-pad up |
| Board or leave when fully open | E | Left face button |
| Next open station while aboard | N | D-pad up |
| Skip to the chosen stop | K | Top face button |
| Change onboard view | C | Right shoulder |
| Move around the platform | WASD | Left stick |
| Look around or orbit the train | Right-drag | Right stick |
| Zoom in or out on board | Mouse wheel | Right or left trigger |
| Re-centre the onboard view | F | Press right stick |
| Toggle the onboard panel | H | Left shoulder |
| Jump | Space | Bottom face button |
| Return on foot to the last platform | Home | D-pad down |

The two passenger views let you look through the windows. The tracking view orbits the train and retreats to a window if obstructed. Changing seats or leaving resets the camera. The panel reappears at each arrival and when using E or K.

If you step into the train's path, the unoccupied service checks its approach, brakes and holds. Move clear to release it. If you lose the station, press Home or use the return button. This only returns you to the starting platform or the last station where you got off. Recovery checks for a free landing and leaves your purse alone. It is disabled during a trip and only available in the isolated trial.

The panel has clickable controls. Use N or Next stop to advance one station. Stay aboard to keep the original ticket, or use E to get off. At your chosen destination the game looks for a safe landing automatically. Stand near either pair of platform doors, about 3.6 m from the track centre. If you walk away, return to the central part of the platform near the door positions. This trial starts as a first-person visitor with a temporary £12 purse. A £2 ticket covers the selected journey. Boarding cancellation before departure refunds it. Reopening the trial resets this test balance. The live character, progression and wallet stay in the full game.

## What to verify

- Smoke checks the actual platform queries, two paid rides, moving exit refusal, both directions, skip, restoration and camera handoff. RoundTrip advances the same timetable at 60× while occupied. It checks ten arrivals. Only a manual Ride test establishes ordinary player control and timing.
- Matrix is a separate scripted ticket and platform test. It starts with £64 of disposable test funds, checks a cancellation and refund, all 30 directed journeys in sequence, both physically blocked door landings at Riffelalp, recovery after removal, an early exit at Findelbach, a final return and refusal at zero balance. It also places the trial pawn 50 m ahead, checks the approach brake, ten seconds of hold, safe recovery to the last station and subsequent restart. It uses skip to accelerate the directed journeys. It cannot replace the moving RoundTrip test or manual input.
- Views records ten local viewport images during a scripted ascent. For a detailed comparison run `.\Run-R48.ps1 -Mode Views -Cabin Original`, then separately `.\Run-R48.ps1 -Mode Views -Cabin Aisle`. Each creates a fresh folder under Saved/R48/Views. Inspect frames 01, 02 and 05 for brightness at the platform, down the aisle and under cover. Check the station views, exterior cameras, ascent and final exit. Verify the images visually even if the file checks pass. The game renders while the train holds each sampled position. Keep private character captures local.
- In Ride, try all six stops in both directions. Check the ramps, operation from each side of the service, underground visibility, exit collision and the Matterhorn view. Capture a first-person screenshot on the platform and an in-car clip.
- The included terrain is the rail-only trial surface. Both vehicle options are original project geometry. The high-detail source model is maintained separately in Git LFS. The original survey and the trial have different height digests. Rails are fitted for this simulation. This is not navigation or live timetable data.
- Single-player trial only. No live save writes, automatic production deployment, multiplayer synchronisation, real payments or operator endorsement. Read SOURCES.md for credits and rights.

This archive is a source handoff. Local preflight and portable simulation checks are separate from Unreal compile, native playtesting and packaged release.

## Compare train finishes

Use a fresh POLARIS trial and run Materials once before comparing. Keep the original shortcut and earlier extractions intact. `-Finish Original` is the default. `-Finish PBR` uses the roughness and metallic values from the original Blender train. On Woodland only, `-Finish Snow` adds a cool lower hemisphere to the skylight as an approximation of light reflected by snow. The cabin lighting, timetable and camera positions remain the same.

```powershell
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish Original
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish PBR
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish Snow
```

Compare the step edge, paint, window reflection and tyre seals at Zermatt, the seat fabric and handrail in the aisle and the shaded side of the train at Riffelberg. Inspect the tunnel and snowfields as well. Keep the previous settings if dark details disappear, the cab glass becomes distracting or snow loses definition. Each capture folder is independent.

## Full timetable check

Use `.\Run-R48.ps1 -Mode Timetable` in a free test window with about 70 minutes available. Leave it running without input or sleep. It takes both scheduled journeys at 1× with ten timestamped arrivals, two paid tickets and normal exit controls. It does not use the skip or wait commands. A bad time, long hitch or missed arrival fails the check. Use RoundTrip for normal short regressions. Ride remains the mode for playing yourself.

## Your last return ticket

The trial keeps the last £2 for Zermatt. Get off early on that last trip and you can continue from the same platform without paying again. Select Zermatt GGB, use Q for a downhill train and press E when the doors open. The panel shows **Paid return**. Cancelling a resumed boarding keeps the ticket and refunds no cash. Arriving at Zermatt uses up the ticket.

## Controller check

Use `.\Run-R48.ps1 -Mode Controls` in a free Win64 test slot. It uses a separate £4 test purse. The running Unreal controller receives simulated keyboard and gamepad events inside the game. Seven pairs of screen coordinates exercise the actual panel hit areas. It tests a cancelled purchase, switching cameras, a moving lock, a stopover on the last paid ticket and return to Zermatt. One clock step begins the motion test. The next-station action is checked by keyboard, pointer and gamepad before returning via the ride skip. It exits after checking the resulting state. Run Ride to play with your own devices. See Provenance/SERVICE.md for the exact sequence.

## Leading cab, destination display and reversing lights

In a fresh POLARIS extraction, run Verify and Materials as usual. The `-Signals` switch requires `-Finish PBR` or `-Finish Snow`. This comparison is optional. The original settings and train master remain unchanged. Use a new empty folder for each source revision. For a private copy with the fitted seat add `-Pose Train` to each game command. Only use Snow with Woodland.

```powershell
.\Run-R48.ps1 -Mode Verify -Finish Snow -Signals
.\Run-R48.ps1 -Mode CabViews -Finish Snow
.\Run-R48.ps1 -Mode Smoke -Finish Snow -Signals
.\Run-R48.ps1 -Mode RoundTrip -Finish Snow -Signals
.\Run-R48.ps1 -Mode Verify -Finish Snow -Signals
.\Run-R48.ps1 -Mode Ride -Finish Snow -Signals
```

While seated use **V**, D-pad down, or the Front cab button to look through the leading windscreen. Right drag, right stick, zoom, F and H operate the camera. V or C returns to the prior passenger view. This gives a view along the line from the driving position. The timetable and door interlocks remain in control. D-pad down on foot still recovers the platform.

CabViews automatically selects Signals. Inspect 02 and 03 for the uphill headlamps and red trailing markers at Zermatt. Frame 04 is the passenger cab view. Frame 05 looks down the covered section above Findelbach. Frame 06 is open alpine daylight. Compare 07 to 08 to see the uphill end change to the rear at Gornergrat. Frame 09 shows the new leading end. Check the illuminated panels read Gornergrat on ascent and Zermatt after arrival. Verify snow, glare, track, tunnel, both displays, glazing and each set of markers visually. The final frame must show the ordinary platform control restored. Keep frames and raw logs local for private candidates.

## Record a ride locally

Use a fresh scenic trial, one free UE 5.9 slot, at least 5 GiB of free space after building, and Python 3.11 or newer with Pillow. Verify, build and prepare Materials first. In a private candidate with the separate fitted clip, add `-Pose Train` to these commands. To film an aisle shot instead of the cab omit `-Signals` from both.

```powershell
.\Run-R48.ps1 -Mode Film -Finish Snow -Signals -Python python
.\Run-R48.ps1 -Mode Verify -Finish Snow -Signals
```

The game makes a £2 test purchase, cuts between six locations on one uphill service, opens the doors at Gornergrat and returns control on foot. Each four-second shot runs at 24 fixed simulation steps per second. The footage shows selected parts of the ride. Use Timetable for continuous elapsed time and Profile for performance. Do not move or resize the window during capture.

In the newly printed `Saved/R48/Views/<capture ID>` folder, review `Gornergrat-R48.avi` and compare it to the 576 original PNGs. Inspect the passage over the bridge, tunnel visibility, seat contact or side view, forest clearance, distant terrain, final camera direction, braking and door travel. A viewer with Motion JPEG support is sufficient. There is no audio. All files remain local. Keep the private candidate, raw logs, images and footage out of public repositories and shares.

If only encoding fails after the launcher's log check passed, preserve the original directory and log. If no AVI exists, run `python -B ride_movie.py <capture ID>` at the project root using the exact 32 uppercase hex characters printed by the launcher. Use a new Film run if any frame or telemetry is incorrect or the output file already exists.

## Finding your train

Look for the white corners and **A** or **B** on the ground behind the yellow line. Both serve the same train. Off the boarding spots the panel gives your nearest letter, distance and direction while you are on the platform. The board below the shelter roof shows the next service and when its doors will open or shut. At either end the next destination changes as the train comes to a stop. Stand clear during closing, wait for riders to get off first and use Q if you missed the departure. No fare is charged until you board.

Press **H**, left shoulder or **Small** on foot to keep the lower half of your view clear. Use the arrows, Q or E as usual. Choose **Full** to see every station at once. On board, H still hides the ride panel.

## Walking and boarding test

Use `.\Run-R48.ps1 -Mode Platforms` on a fresh Win64 build. In a fitted Woodland candidate use `-Finish Snow -Pose Train`. Optional `-Signals` also checks both direction changes. Leave the mouse and controller alone. This is an unattended diagnostic. It pauses the service clock for each walk and uses ride skips between stations.

The test checks that switching panels discards any held click. It checks that the compact buttons lie in the upper half of the viewport before accepting each picture. The real player starts at A, walks to read the shelter board between the two doors and attempts to board from that gap. That attempt must fail without taking money. The character continues to B and boards from there. The test checks the B window and capsule before and after the ride, steps off at B and walks back to A. Repeat at all six stops. Require six BAY records in addition to the six CROSS records. In these builds expect 46 events for Light or 66 with the fitted Snow passenger, plus one for Signals. The final return to Zermatt takes the last £2. Check the twelve local game views in the folder printed by the launcher. Review the physical paint, panel alignment, station labels, current destination, legibility, floor contact and camera. Only a normal process exit, log acceptance and human visual review establish the result.

For an optional **coach B seat check** on a private fitted candidate, add `-SeatScan -Pose Train` to Platforms or Ramps. Expect twelve extra FOOT readings on the corresponding ride, in pairs before and after the skips. Check car B, the signed distance of both shoes and the cushion from their surfaces and a report of twelve in range. That makes 78 events with fitted Snow on Platforms and 90 with Ramps, plus one for Signals. Review attachment and the view across the aisle during play. Leave SeatScan off for normal play, filming and performance measurements.

## Ramp and terrain test

Use `.\Run-R48.ps1 -Mode Ramps` after the ordinary Platforms comparison. For fitted Woodland use `-Finish Snow -Pose Train` with optional `-Signals` as above. This scripted trial takes several minutes. It keeps all six original A to B checks and adds a walk to the mountain and back **before** each crossing. The train clock is held while walking.

Each player starts at A, follows the clear lane to the head of the ramp and walks down onto the actual terrain. The lower landing is 1.8 m past the handrails. The camera turns toward the platform. Check the compact ticket panel for directions, then check the passenger's feet and the alignment of the concrete, rails and terrain. The game confirms that the capsule rests on the generated mountain and a purchase there is refused. It walks back up the ramp to the instanced deck and then completes the ordinary platform crossing and paid ride. The test uses movement input for each foot journey. Recovery or a skipped walking section invalidates it.

Expect six RAMP_LAND and six RAMP_BACK events, a RAMPS_PASS record, six lower landing images and the twelve original platform images. With the two-coach test the total event count is 58 with the basic light train or 78 with a fitted Woodland Snow passenger, plus one for Signals. Confirm that all 18 local frames are distinct. Check the return to Zermatt, the last balance of zero and a successful Verify. Keep local footage, raw logs and the private character on the test machine.

Ramps also checks for one `EBM_R48_TERMINI stops=2 shoes=4 lamps=4 clamps=4 pieces=107` line before the ENTRANCE and GEOMETRY lines. These extra construction checks leave the event totals alone. Use the verifier from the same source revision as the build. In a separate Ride with prepared glazing and Signals, use V to look at the pair of red markers through each arriving cab. Walk to the end of the platform to check the gap, mast supports and overhead wires.

For a separate **walking map check**, use `.\Run-R48.ps1 -Mode Ramps -WalkMap`. Add `-Pose Train -Finish Snow` for the private fitted version. The character opens Map from the compact panel on each lower landing. Compare each rose marker with the character's facing direction towards the entrance. The green train marker should still be visible. Check the station name, the distance to the platform (about 17 m) and the single Close button. The trial attempts to board and change destination while the chart is open. Both must leave the journey unchanged. Look for six extra ON_FOOT records and 24 distinct images. The map option adds six events with or without SeatScan. Keep these files local.

## Reading the R48 map

Use M, the left controller menu button or Map in the title bar. The right face button also opens the map outside a transfer gate. When the map is open the right face button closes it, including at Zermatt. A transfer always takes a separate press. At the doors choose a station by its dot, name or row. The mint marker shows the train. Orange shows your destination. The chart never buys a ticket. Close it to wait or board. On board, the map tracks your journey and estimates arrivals. The train keeps running. Climbing grades, doors, platform clearance and fares follow the same live service.

On foot away from the doors, the rose marker shows where you are facing. The highlighted station is the nearest by direct distance. Stay on the safe side of the track and follow the ramp signs when close. Beyond the map edge the arrow points towards your off-map position.

Use `.\Run-R48.ps1 -Mode RouteMap` for the separate map check. The fitted scenic comparison uses `-Pose Train -Finish Snow`. Four game captures should show map selection in Zermatt, the uphill ride, the return selection at Gornergrat and the downhill ride. Check the live dot, text, arrival rows and click areas. Two keyboard dispatches, one menu and one right face button press and nine screen interactions are scripted inside this trial. The train clock jumps between views.

## Walk out of the station

In a new connected test, the rear of the Zermatt entrance points back to High Ridge. Walk down the ramp, stop about two steps beyond the handrails, and use T, B or the transfer button. You can also transfer from either marked Zermatt door. The incline and the other stations have no transfer. The map must be closed first.

After the normal connection checks, run `.\Run-R48.ps1 -Mode ConnectionExit -Approach Direct -Pose Train -Finish Snow` in a fitted private copy, then try `-Approach Walk`. Require the terrain landing message, the regular High Ridge return result and successful Verify. This uses a separate village map load and the trial fare purse. No map edits are needed.

## Follow the Matterhorn

With prepared POLARIS glass and PBR or Snow, a paid journey through the area around Riffelberg offers **Skip to Matterhorn**. This advances the current ticket. Within the two stretches the same button reads **View Matterhorn** and does not move the train. Use **Back to my view** or look around manually to stop following. **H** hides and restores the panel. A normal ride keeps your camera under your control.

Use `.\Run-R48.ps1 -Mode Panorama -Stock Polaris -Finish PBR` for the isolated scripted check. A fitted scenic trial can use `-Finish Snow -Pose Train -Signals`. Expect two paid rides, a walk from A to B on the summit platform, four local viewport images and £8 left at Zermatt. Check the actual mountain and window in each picture. The test uses skips and does not measure physical mouse input.
