# R48 passenger service | V2-023A

## Journey contract

Departures alternate between Zermatt GGB and Gornergrat with Findelbach, Riffelalp, Riffelberg and Rotenboden in order. The train keeps the same uphill end when reversing. A single-player passenger may select any other station, wait for the matching direction, pay on boarding, ride, get off early or skip to the selected stop. The skip traverses the same ordered arrival events and never debits a second fare. The target stop holds until an exit is clear. A cancellation before departure refunds the fare.

This is a game timetable. The operator [POLARIS description](https://www.gornergrat.ch/en/pages/polaris) and [route information](https://www.gornergrat.ch/en/) inform it. A 33-minute running time from the start of closing at one terminus to fully open at the other includes 15 seconds at each intermediate stop. Terminal turn time is 24 seconds. The 1.6 second powered door motion and provisional £2 whole-journey fare are design assumptions. The virtual car uses a 12 second smooth velocity ramp each side of cruise. Uphill and downhill ceilings are 30 and 20 km/h. These settings do not represent an operator timetable or dispatch system.

## Portable validation

Use C++17. The exact header in Source/ElasticBandManV2/AlpineRail is consumed by both the native actor and the standalone tests.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Werror -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_alpine_run.cpp -o /tmp/r48-test
/tmp/r48-test
```

The default is a synthetic test fixture. It checks invalid tracks, all 30 ordered station pairs, out-of-range calls, direction, insufficient funds, double charges, cancellation, early exit, door obstruction, a blocked destination, reversal, a terminal round trip and motion across frame rates. Keep the profiled-route test separate. It adds the actual station and geometry checks after generation using `-DEBM_SURVEY`.

These tests examine the deterministic motion and ticket logic. Engine collision, input delivery, character presentation, visual quality and map integration require separate native checks.

## All-station native test

Run `.\Run-R48.ps1 -Mode Matrix` on the current independent UE 5.9 project. This mode alone provisions £64 of trial credit. The Euler tour in RailJourneys.h visits every ordered station pair, starting each trip at the preceding stop. The primary script uses the same destination, wait, board, leave and skip actions as the game. Its first journey puts two temporary collision boxes over the six candidate landing positions at Riffelalp. The train must hold its position and keep the existing ticket while two simulated minutes elapse, then allow a safe exit after both obstructions are removed.

There are 33 board and exit transactions. The first refunds a cancellation. The next 30 cover the directed pairs. Then a Gornergrat ticket is surrendered early at Findelbach. A final trip returns to Zermatt and the next attempt is refused at £0. The independent PowerShell parser checks the balance and order at every stage, all seats and restorations when testing Classic Coil, and strictly increasing skip counters. Missing, repeated, reordered or contradictory events fail the test. Preserve the earlier Smoke and RoundTrip tests. The matrix accelerates service and cannot validate human controls, path rendering or a continuous journey.

## In-car information and the fare panel

Each cab partition now has a two-line passenger board. During travel it shows the upcoming station and the remaining time to fully open doors there. At a stop it identifies the platform, reports opening, dwell or closing, and shows a hold instead of a false countdown when the doors cannot close. The sign remains visible from the aisle with the fare panel hidden. Changes are limited to the next displayed second, a different station or a state change. The passenger panel distinguishes a cancellation with a refund from getting off en route. In motion it shows both the next stop and the ticketed arrival time. Wide screens also show the altitude above the survey datum converted back to metres above sea level.

`RailBoards.h` derives the estimate from the same acceleration profile, door travel, intermediate dwell and terminal timing as the train. The portable test visits all 30 station pairs and checks the estimate against actual elapsed time every 187.5 ms. It also exercises an obstruction during closing at Zermatt and confirms the timer resumes with the correct turn time. The fitting checks measure contact with the cab face, verify each part is supported, and reject overlaps.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_boards.cpp -o /tmp/r48-boards
/tmp/r48-boards
```

The `panels` and `boards 4 5 24 32` commands in `Tools/Alpine/rail_replay.cpp` export `panels.tsv` and `departure-boards.tsv` for a matching Rotenboden still. Use `--camera aisle --information` in the Blender viewer. Blender downlights are illustrative. Native label direction, scaling, contrast, coverage and performance require inspection in the actual game.

## Track occupancy in the isolated trial

[RailProtection.h](../../Source/ElasticBandManV2/AlpineRail/RailProtection.h) supplements the door interlock and moving vehicle envelopes. It checks the local player's upright capsule against the two rigid halves along up to 26 m of track ahead of their current position. A 25 cm look-ahead sampling step and 1.8 m braking margin precede a stop. The controller scales the existing schedule clock using the remaining room and a nominal 85 cm/s² braking limit. A sudden intrusion may require an immediate stop. Clearing the route restores motion progressively. A seated passenger does not obstruct their own train. The unoccupied model caps an exceptional frame stall at one second. It is a game safeguard for one local character, without AI or network signalling.

Use **Home** or D-pad down when lost on foot. A visible recovery button is available away from the doors. The Entry trial alone can return the existing visitor to Zermatt or the most recent successful exit, after the normal walkability and capsule checks. Recovery cannot change the ticketed destination, pay a fare, skip a journey, buy currency or relocate a player during combat. The full game retains its existing controls.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_protection.cpp -o /tmp/r48-signal
/tmp/r48-signal
```

The portable checks cover all ten directed station legs, a sequence of bends, 30 and 120 Hz, 400 ms stalls, the platform edge, a station obstruction and three capsule radii for the first departure. In Matrix the additional script starts with a zero balance and a test pawn on the track 50 m from the articulation. It requires braking clear of the capsule, ten seconds of stopped simulation, return to the last platform and resumption of service. The scripted case accelerates time. Inspect an ordinary approach and a late crossing in a free Windows slot before accepting the gameplay behaviour.

## Platform ticket selection

The arrival platform gives every stop a named panel tile. Choosing it only changes the destination. It cannot spend the fare. The current stop is labelled and disabled. Left and right cycling still works. Each destination shows the travel time from start of closing until the doors open at that stop. The selected direction also shows how long until an appropriate train opens here. Q skips the wait and E pays to board. A last-second purchase preserves three seconds of boarding time without adding them to the displayed running time. Times assume clear track and doors. A door hold suspends the relevant forecasts.

The offer samples a copy of the real timetable. Tapping one destination, moving to another platform or changing a ticket during a press cannot authorise an accidental purchase. Compact displays use two rows. The test simulates 762 timetable samples across all directions, checks the advertised time against the actual door state and measures tile bounds at 77 viewport sizes. Manual pointer input still requires native testing.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_tickets.cpp -o /tmp/r48-tickets
/tmp/r48-tickets
```

## Normal-speed service audit

Use an empty native slot with about 70 minutes available. Leave existing shortcuts, saves, builds and the live game alone. In a clean, verified standalone trial, choose the same stock, cabin, finish and scenery used for the quick round trip. Run `.\Run-R48.ps1 -Mode Timetable` once. Do not pause, send input or suspend the machine. A long pause can invalidate the measurement. The launcher allows 85 minutes including application start. On timeout it leaves the process alone for inspection.

The character boards uphill without using the waiting command and pays for both trips. The arrival test uses ordinary Tick time. It never advances the clock manually or selects Skip. Two 33-minute passenger runs, two 24-second terminal dwells and the final exit delay take about 4,009 seconds. Subtracting the remaining terminal dwell on boarding gives a consistent journey clock from door closing to arrival. Check the ten TIME and OPEN event pairs, direction, fare, safe exit and normal return to walking. A separate count and time check prevents accepting a quick round trip or a truncated log.

The observer integrates the supplied game deltas, tracks a separate monotonic clock and derives the expected time at each station from its share of the 1,844-second distance budget plus powered doors, ramps and calls. It requires a single arrival per event and validates direction, chainage, closed doors while moving, zero speed on arrival, time and speed limits. It rejects a skipped interval longer than half a second and reports sustained wall time divergence over 2.5% plus 2 seconds. This is a scripted endurance check. It cannot establish human input quality, platform accessibility or mobile frame rate.

```sh
g++ -std=c++17 -pthread -O2 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_timetable.cpp -o /tmp/r48-clock
/tmp/r48-clock
python Tests/Alpine/test_rail_timetable_log.py --pwsh pwsh
```

The default portable test drives the real C++ service with 12 simulated frame sequences and failure injection. For a paced host-only check run `/tmp/r48-clock --wall-clock`. It uses a monotonic clock and does not load Unreal. Report that outcome separately from any Win64 native evidence.

## Keeping the last trip home usable

The standalone Entry trial has no income. It keeps the final £2 for a journey to Zermatt. If you leave this paid journey at an intermediate stop, the platform shows **Paid return**. Board again from that same stop towards Zermatt using Q and E. Repeated breaks further downhill are allowed. Before leaving the original boarding platform a cancellation returns the £2. Stepping off a resumed ride keeps the existing credit and returns no cash. Credit expires when the journey reaches Zermatt, the player is replaced or the process closes. The transfer back to ski hire remains free. Only the isolated trial uses this rule. A real wallet follows the existing fare rules.

The ticket test above exercises all 31 combinations of a final return from one of five origins with stops along the way. It tries interruptions with closed doors, blocked platforms, wrong stations, uphill destinations and repeated cancellations. The same 30-pair Matrix must still end at Zermatt with no money and reject a new journey. A native check should spend £8 on two return trips, buy a £2 ticket to Gornergrat, then use the last £2 to come back. Stop at Rotenboden and Riffelberg on the way back and confirm £0 throughout. Check that the active ticket survives a cancelled continuation and that no credit remains at Zermatt.

## Controller and paid stopover check

Use a new extraction of the nominated revision. Verify its files before and after building. Use the normal stock, pose and finish flags. Run `.\Run-R48.ps1 -Mode Controls` only in a free native test slot. A fitted private run uses `-Finish Snow -Pose Train`. The separate Controls process starts at Zermatt with £4. It delivers 17 keyboard taps and ten gamepad taps inside the local Unreal PlayerController and observes both edges at the actual input bindings. Seven press and release pairs target the HUD hit rectangles, including a drag off the selected tile. No operating system input or device outside that game is used.

The script advances the clock once out of Zermatt to test the moving lock. N brings the train to Findelbach and the Next stop button brings it to Riffelalp. The original ticket still goes to Gornergrat. D-pad up on the descent reaches Rotenboden. Both longer sections use K or the top face button. The return test must keep its last ticket after an early exit and a cancelled reboarding. A successful run ends on the Zermatt platform after all 35 state checks, ten station calls, five boardings and restorations, one £2 refund before departure, two paid tickets and £0 remaining. The independent parser rejects a missing input marker, wrong source, unexpected charge, retained credit, incorrect view, hidden status or omitted character restoration.

A passing log verifies the test window's input and service paths. It cannot verify a physical device, desktop focus, mouse capture, user comfort, network input or the unaccelerated timetable. For a manual check use Ride. Select Findelbach on the screen, pay with E, immediately cancel with the left face button and check the £2 refund. Travel to Gornergrat, change camera with C and right shoulder, hide the panel with H and bring it back with left shoulder. Try N, Next stop and D-pad up. Check K and the top face button separately. Step off on the way down. Use the same controls with a real controller and mouse if available. Preserve old shortcuts and keep all private imagery local.

For a portable replay compile `Tests/Alpine/test_rail_controls.cpp` with C++17 and the `Source/ElasticBandManV2/AlpineRail` and `Tools/Alpine/NativeTrial` include paths. Run `python Tests/Alpine/test_rail_controls_log.py --pwsh pwsh` to test the parser. Both use synthetic inputs. The portable replay cannot establish the native outcome.

## Portable real-time service result on 24 December 2026

The [continuous C++ run](portable_timetable_20261224.txt) returned to Zermatt in **4,008.019178 seconds** on the host monotonic clock. The train covered both 9,393.29 m legs in 242,904 integration steps with no skipped or accelerated time. Starting with £12, the passenger paid £2 at each terminus and left the train at Zermatt with £8. Two 24-second terminal waits are included in the total. The clocks and counts in this table restart for the downhill leg. Times exclude the wait before the doors close, while step counts include it. The first observation after each fully open door is rounded to milliseconds.

| Call | Station | Scheduled s | Observed s | Difference ms | Steps in direction |
| ---: | --- | ---: | ---: | ---: | ---: |
| 1 | Findelbach | 350.950 | 350.960 | +10 | 22,767 |
| 2 | Riffelalp | 842.268 | 842.278 | +10 | 52,956 |
| 3 | Riffelberg | 1349.780 | 1349.784 | +4 | 84,011 |
| 4 | Rotenboden | 1661.334 | 1661.350 | +16 | 103,041 |
| 5 | Gornergrat | 1980.000 | 1980.010 | +10 | 122,254 |
| 6 | Rotenboden | 303.666 | 303.674 | +8 | 19,930 |
| 7 | Riffelberg | 615.220 | 615.228 | +8 | 38,481 |
| 8 | Riffelalp | 1122.732 | 1122.747 | +15 | 68,872 |
| 9 | Findelbach | 1614.050 | 1614.056 | +6 | 98,922 |
| 10 | Zermatt GGB | 1980.000 | 1980.009 | +9 | 120,650 |

The highest recorded speed was 509.398 cm/s in both directions. Each call passed the stop order, zero speed, correct chainage, open door and direction checks. The final balance check passed. The largest rounded timing difference was 16 ms. Operating system scheduling affects these differences. The number of integration steps does not describe graphics performance.

The command `/tmp/r48-clock --wall-clock` in [Normal-speed service audit](#normal-speed-service-audit) uses a steady clock with a 16 ms sleep target. This run used GCC 14.2.0 on Linux at `cefa16e39eff46f92400e6aaeb28ebaf24d8a45b` from 06:28 to 07:34 UTC. The timetable, track, movement, protection and test inputs remained byte-identical through `5ecacb1261d9bd82c1fad4f3828f7a8d5557590f`. Full text output SHA-256 `b406d329dfa4a9f71c29e24551a59b53ec46f357335512572fa21f723362736c` with LF endings. Use the separate Win64 Timetable mode for actual world collision, animation, camera and game frame timing.

### Independent repeat on the passenger-service branch

A second [complete paced return](portable_timetable_c13d6e4.txt) ran on Linux at `c13d6e4fd893d6badf85dc84c96d95897e7b8129` on 24 December 2026 from 08:37:55 to 09:44:43 UTC. The service reached Gornergrat after 1,980.012 s and returned after a downhill leg of 1,980.005 s, excluding terminal waits. It held all ten calls, charged £4 across two boardings and ended on the Zermatt platform with £8. The text log has LF SHA-256 `e7e5bad65143649fa5bf6b269da798e6ef8d8294f4ca10a21c4c22c39da264c0`.

| Run | Elapsed including waits | Integration steps | Position samples | Largest call delay | Largest position residual |
| --- | ---: | ---: | ---: | ---: | ---: |
| cefa16e3 | 4,008.019178 s | 242,904 | 201 | 16 ms | 2.804 cm |
| c13d6e4 | 4,008.017112 s | 225,118 | 187 | 32 ms | 2.770 cm |

The [independent checker](../../Tools/Alpine/check_rail_clock.py) recomputes the 3D distances from the survey vertices and integrates the acceleration, cruise, braking, door and dwell times. It compares the two-decimal sample logs at their printed precision. The measured coordinate includes the 32.65 m survey headshunt. The residual measures agreement with the printed clock values. It cannot establish physical track accuracy or rendered-frame timing. The samples occur every 1,200 integration steps. Both trials use the actual host clock and no ride-skip commands. The camera, native controller, Windows collision and private character require separate acceptance.

```sh
python3 Tools/Alpine/check_rail_clock.py Design/Alpine/portable_timetable*.txt --json
python3 Tests/Alpine/test_rail_clock.py
```

## Boarding at the station

Each platform has two marked boarding areas. **A** is 4.85 m uphill of the train joint, **B** is 4.85 m downhill. Walk between the white corner marks, behind the unbroken yellow safety line. The green lanes leave a passage for other riders. When on the same platform outside the boarding areas, the HUD gives the nearer letter, approximate direction relative to the view and horizontal distance. It does not route across the track or over the valley. Select the destination, use Q to wait if necessary and E to board.

The hanging panel occupies the empty second shelter bay. It points to the terminus served on the next departure, including the reversal at each end of the line. ARRIVES counts down to fully open doors, CLOSES to the start of closing. OPENING, STAND CLEAR, LET RIDERS OFF and ON HOLD supersede those times whenever necessary. The board reads IN SERVICE when a future arrival requires a passenger to get off safely first. It displays the station name during holds with no known departure. The sign cannot change the service clock or purchase a ticket.

For a clear view of the ground, use **H**, left shoulder or **Small** while walking. The smaller panel sits in the upper left. Use the arrows to change destination and M for the map. Wait, board, the fare balance, the warning to clear the line, paid returns, Home and the High Ridge connection remain available when applicable. H or **Full** restores the original panel. H on the train still hides the ride display. A new journey launches with the full panel.

White corner marks, approach bars and green queue lines have a dark enamel border. The white and green swatches have respective contrast ratios of 15.07 and 6.75 against the backing before lighting. These are source colour comparisons. Check sunlit and shaded views in the game separately.

The paint lies on the same inclined deck as the passenger capsule. It adds no collision. The sign corners stay 2.19 m above that surface, behind the walking strip. The original clear landing checks, the two door controls and the yellow stripe remain active.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_platforms.cpp -o /tmp/r48-platforms
/tmp/r48-platforms
```

The portable test checks 324 markings and 192 undercoats. Each raised mark has support across its entire area, with no overlap between solids. It also checks attachment to each actual canopy, the original threshold limits, 96,600 departures sampled at quarter-second intervals and the caller's actual door events. The ticket test checks 308 small panel layouts across 77 viewport sizes. The first native walks are recorded in [the Windows evidence](NATIVE.md). Compare the new paint, unobstructed view, tilt, clipping, text widths and direction at all six stations in a fresh build.

## Check both ends of every boarding area

In a fresh build, use the [Platforms test](../../Tools/Alpine/NativeTrial/START-HERE.md#walking-and-boarding-test). This opt-in test uses the trial character, the ordinary character movement component, a player camera, the same ticket commands as Ride and six paid legs. The service waits at each platform to make the photo and movement checks repeatable. The initial landing and each train exit use the existing safe platform procedure. The walk supplies movement input only. It rejects an unsupported or penetrating floor, incorrect station, displaced landing, a jump across the path, mismatched ticket balance or a successful purchase in the gap.

Each station has two photos, first looking along the platform from door A, then towards the hanging sign from the gap. A 9.44–11 m horizontal walk must lead to door B. The character then takes the next uphill service, or the return to Zermatt from Gornergrat. Check the exact six departure destinations, terminal reversals, £12 spent, ten arrivals, £0 balance and restored player control. The sign identifies the terminus of the service even when the ticket is for an earlier stop. Six skips are intentional. These runs make no real-time or physical gamepad claim.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial Tests/Alpine/test_rail_deck.cpp -o /tmp/r48-deck
/tmp/r48-deck
python3 Tests/Alpine/test_rail_deck_log.py --pwsh pwsh
```

The portable simulation approximates walking inertia, including a different delta on the movement tick after the input. It checks 36 six-ticket returns over three speed caps and twelve tick patterns. Pillow and PowerShell are used for the separate synthetic image and log tests. No test fixture establishes that the platform is usable on a Windows build.

## One stop at a time

Use **N**, D-pad up or **Next stop** aboard the train to advance to the next open platform. Stay aboard to keep travelling on the original ticket. **E** lets you step off during a stop. **K** still takes you straight to the booked destination. The last paid return retains its existing stopover protection. On foot D-pad up still waits for a service. These controls require a build containing this update.

The service uses the same phase transitions as ordinary travel. It completes the current arrival if doors are already opening, keeps the scheduled dwell, refuses a doorway obstruction, and cannot pass the ticketed station. At the destination the normal safe exit runs. Commands are blocked while the map is open.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_call.cpp -o /tmp/r48-call
/tmp/r48-call
```

The portable comparison covers 116,766 service positions, all 30 directed journeys, intermediate exits, four breaks on a final paid return, blocked doors and a rejected exit when the landing is unsafe. The updated Controls log expects 57 events on Light and 75 on a fitted Snow build without Signals. The older #73 report covers the earlier control sequence.

## See the Matterhorn from a paid seat

On an updated detailed trial with prepared glass, **Skip to Matterhorn** appears only if the current ticket crosses a viewing stretch ahead. At the stretch, **View Matterhorn** follows the summit through the passenger window at the current speed. The camera keeps the horizon level and the summit just above centre. **Back to my view** returns to the previous seat or cab. Moving the view manually, opening the map, selecting a different camera or leaving that stretch ends the follow. **H** still hides the panel for a clean view.

| Stretch | From survey origin | Approximate duration | Uphill station pair |
| --- | --- | --- | --- |
| Lower | 5,340–5,520 m | 35.34 s | Riffelalp to Riffelberg |
| Upper | 6,640–6,890 m | 49.08 s | Riffelberg to Rotenboden |

Distances include 32.65 m before the first passenger stop. Both stretches work in reverse. For example, a trip from Gornergrat to Riffelberg can see the upper view but never jumps past Riffelberg to see the lower one. Skipping is explicit and optional. It advances the same service clock through any intervening stops, leaves the destination, return credit and wallet intact and does not buy a ticket. There is no automatic move to a different view on a normal journey. Use **N** instead when you want to call at each station.

The C++ [view check](../../Tests/Alpine/test_rail_vista.cpp) uses the fitted terrain's actual summit vertex at local (−7030, 2745, 1677.06) m. This puts the sampled peak at 4,477.06 m above the survey datum. At one-metre intervals it checks the centre ray against the POLARIS triangles, the civil structures, a conservative treetop height and the intervening ground. It samples two near-window offsets in coach A and the shared opposite window in B. The 1,296 rays have at least 6.35° of separation from foreground terrain over the first 72% of the sightline. The clock check covers all 30 directed tickets, 34 viewing opportunities, a closing-door obstruction, re-opening, stale offers and both terminal reversals.

Run `python3 Tests/Alpine/run_portable.py "$cache" --case vista` after preparing the [public cache](PORTABLE.md). These checks do not measure the rendered image. Check glass transparency, passenger clipping, exposure, sky and input in a native development build before accepting the view. The earlier desktop shortcuts predate it.

## Native Matterhorn passenger check

From a newly prepared detailed trial with the change above, use the same Windows Build and Materials steps as the other [native tests](NATIVE.md). The new mode is **Panorama**. Run one of the following in the test directory using Windows PowerShell. The second example needs an authorised private candidate with the fitted clip and the scenic data.

```powershell
.\Run-R48.ps1 -Mode Panorama -Stock Polaris -Finish PBR
.\Run-R48.ps1 -Mode Panorama -Stock Polaris -Finish Snow -Pose Train -Signals
```

The camera test runs in the isolated Entry level and uses the actual screen rectangles. It presses the viewing button and drags away without moving the train, then taps again to reach the selected point. It measures the player camera against the appropriate eye and checks the summit projects above centre. A second button leaves the view. Re-entering on the same stretch must leave the paid train at exactly the same distance. Scripted time advances through the rest of the stretch, then the normal tick must return to the previous camera.

| Local image | Physical seat | Travel | Arrivals | Trial balance |
| --- | --- | --- | ---: | ---: |
| 01-A-Lower.png | A | Riffelalp to Riffelberg | 2 | £10 |
| 02-A-Upper.png | A | Riffelberg to Rotenboden | 3 | £10 |
| 03-B-Upper.png | B | Rotenboden to Riffelberg | 6 | £8 |
| 04-B-Lower.png | B | Riffelberg to Riffelalp | 7 | £8 |

The passenger exits at Gornergrat, walks the 9.44–11 m across the gap between doors and returns from B. The final exit must restore collision, movement and the player camera at Zermatt B. The wrapper checks four unique PNG containers and the ordered event log. Inspect the actual glass, sky, snow, silhouette, rider clearance and panel manually in each image. Keep all captures and raw logs private. A passing file check cannot certify visual quality. This scripted sequence uses ride skips and synthetic panel events, leaving continuous native timing, physical mouse and gamepad interaction for separate runs.

On a development host, use `python3 Tests/Alpine/test_rail_panorama_log.py --pwsh /path/to/pwsh` to test the parser with deliberately synthetic data.

## Five times travel on a manual ride

[PR #74](https://github.com/liamjfx-source/elastic-band-man-2/pull/74) introduced the owner's fivefold travel preview at d1ffe800. A host reproduction of the moving-frame multiplier gave a 1,980 s quote for a ride taking about 457 s. In a frame spanning an arrival, the extra time also reached the start of opening. Keep the camera assessment separate. **Do not apply a second multiplier in Tick.**

Here the service holds the choice for its lifetime. A single standard trip has 1,904 seconds of movement, 16 seconds of door actions and 60 seconds of intermediate dwell. At 5x, motion lasts 380.8 seconds. The total is 456.8 seconds from the beginning of closing to fully opened doors. With the initial 24 seconds at both ends the scheduled return takes **961.6 s**. Shorter fares use the actual lengths of their legs. Each movement has a 12 s speed ramp in nominal railway time. The wall duration of that ramp is 2.4 s. Wheel and gear rotations still use measured distance.

The clock, tickets, platform and ramp boards, route map and High Ridge session all use the same service in player seconds. Motion samples use the uncompressed rail time. Doors and dwell consume only the remaining real fraction of a boundary frame. The nominal speed display stays inside the existing train limits. The camera, passenger input, level load handling and real-time timetable audit keep their normal clocks. A full departure can be held by a person obstructing the door or track.

On the platform the empty train still checks for a pedestrian. The approach limiter bounds its substeps in railway time, including when a single frame spans door closure. A stationary pedestrian near a probe boundary could cause 20 cm of renewed movement on a 400 ms frame. A stopped train now waits for one 25 cm search interval of extra clearance before releasing. The portable protection tests include both speeds, both directions and all ten adjacent legs. Try a human walk and the real game rate on a separate candidate before accepting the change.

```sh
python3 Tests/Alpine/run_portable.py "$cache" --case fast --case protection --case timetable
```

The preview fixture checks all 30 fares, 22 first Matterhorn seeks, door reopening and refunds, High Ridge transfer and seven full return simulations with fixed and varying frame intervals. Compile the fixture with the same includes as run_portable.py and pass `--wall` for an independent real-time host run. The ordinary timetable audit rejects a preview service. [Windows launch and manual checks](../../Tools/Alpine/NativeTrial/START-HERE.md#travel-at-five-times-speed) apply only to the new build.
