# V2-023A • native railway test evidence

## 24 December 2026, 04:02 UTC

Dot's test entry in the team development register reports the following on the separate UE 5.9 Win64 trial at `e1e6fea30a0da532ffc15da0fe3c5b4cdd1bcf99`. This section summarises that operator report. The public branch contains no private project or raw Windows log.

| Check | Reported outcome |
| --- | --- |
| Original survey and operating terrain | 16 tiles and 24 joins verified. The 249,966-vertex and 498,922-face surface reproduces the reference digest. |
| Baseline archive on Windows | 32 manifest inputs verified. ZIP SHA-256 `daee7201d4f3c10fb2b2d40cd76b3bc5f6bbf95e180a41913976af59ac084b07`. |
| UE 5.9 Win64 compile | 10 of 10 actions succeeded in 76.89 s. |
| Scripted Smoke | Exit 0. All 12 ordered events passed in 3.76 s. Six station landing checks, moving exit lock, two fares, three cameras in each direction, skip and restoration. |
| Accelerated RoundTrip | Exit 0. All 20 ordered events passed in 68.76 s. Ten arrivals, doors open at zero speed, uphill and return, final £8 test balance, movement, collision and camera restored. |
| Visual evidence | The operator captured a platform screenshot. Its existence is reported here. A separate review is required for character animation, glass, normal-speed travel, UI and visual performance. |

This result applies to the baseline only. Dot also reported successful source and binary preflight on the [detailed test](OPERATING_STOCK.md) at `2844d83e3b832f1c9efd418620ac34786fdbf309`. All 40 inputs matched, including the vehicle and ground. Windows ZIP SHA-256 `7e9ccac565c4363f8318d11a256e227256268e7a0f897a502d4942506922de83`. Compile was underway at that checkpoint. [Classic Coil seating](COIL_TRIAL.md) needs its own run.

## Incorporating the native feedback

Windows checkout had converted the profile line endings, requiring a manual LF restore in the baseline. The updated .gitattributes pins the dataset to LF. The generator and profile checks now treat only CRLF and LF as equivalent, rejecting other byte changes. The optional finish pass now requests commandlet rendering and D3D12/SM6 for shader work. Keep earlier verified candidates intact.

The live level, launch shortcut and saved game have not been migrated. The existing world junction needs a separate measured successor. The real-time 33-minute ride in each direction and the manual desktop and gamepad interaction paths have not been established by these accelerated tests.
