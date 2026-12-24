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

## 24 December 2026, 04:13 UTC

Dot published the [signed-off standalone test record](https://github.com/liamjfx-source/elastic-band-man-2/blob/a5cf73fc94c9d25a3545d9cd11be5bc0059fdc27/Design/Alpine/DOT_NATIVE_QA_20261224.md) in PR #54. It supersedes the preflight note above for the detailed snapshot `2844d83e3b832f1c9efd418620ac34786fdbf309`. The separate Windows test shortcut targets that revision.

| Detailed candidate | Operator result |
| --- | --- |
| UE 5.9 Win64 build | All 11 actions passed in 73.41 s. |
| Material generation with rendering enabled | Both assets saved, exit 0, zero errors or warnings in 208.42 s. |
| Startup | Stock 3091, 27 groups, 329,224 faces, glass and paint enabled, 33,887 fixed elements, 12 walkable landings. |
| Detailed Smoke | Exit 0, 13 of 13 events in 3.76 s. |
| Detailed RoundTrip | Exit 0, 21 of 21 events in 68.78 s. Ten arrivals, £4 paid and player state restored. |
| Lightweight comparison | Exit 0, Smoke 12 of 12 events in 3.76 s in the same project. |

The tester's platform image shows the accessible seats and doorway. The carriage interior was reported too bright. That private screenshot is outside this repository. Use the verified detailed candidate as a reference before comparing new lighting. Camera controls, matrix checks, private passenger staging and later revisions need their own test records. No updated build replaces the tested shortcut here.
