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
