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

## 24 December 2026, 05:04 UTC

Dot's [second Win64 receipt, PR #56](https://github.com/liamjfx-source/elastic-band-man-2/blob/b7cf0fb1ca29f9e43ae45c784f5a6d9e6b5f18fb/Design/Alpine/DOT_NATIVE_CABIN_QA_20261224.md) covers `0af7a0222c9cc454e99debf5f1f5e4c22e2292c8`. The new **Blackwater V2 - Gornergrat Railway (Cabin Test)** shortcut targets that build. The earlier POLARIS shortcut is intact. Loading the game on the existing world is a separate decision.

- Win64 build 11/11. Local paint and glass generated. Five native test processes exited normally.
- Smoke 14/14 events in 3.75 s. RoundTrip 22/22 in 68.76 s with ten calls in both directions combined, £4 total trial fare and player restoration.
- Matrix 136/136 in 7.68 s. All 30 directed trips, cancellation and refund, real landing obstructions and release, early exit, final refusal at £0 and movement restoration passed.
- Views Aisle and Original each passed 18/18 in 20.35 s. Dot reviewed all twenty distinct 1440 × 900 gameplay frames and sent selected images directly to Liam. The central doorway crop above the HUD dropped from 24.36% to 0% near-white pixels at RGB minimum 245. In the tunnel the corresponding whole-frame values were 5.01% and 1.31%. Retain the Aisle cabin as the preferred test. The carriage exterior needs more reflected light. The ground appears bare with hard facets.

This evidence excludes later information panels, the empty-service approach brake, the private character and the woodland edition. The full duration, unscripted gamepad or mouse interaction and the original world join still need separate native testing.

The private adapter is staged under `Source/ElasticBandManV2/AlpineRail`. The original private build could not find the parent module headers. Dot supplied a two-include correction in `e492c8ecabd2ed5130ef818ea393ee80daf75ce3` after #55 had merged. It is carried here via `98114aa8a42d3a695ffa56b462615c692ddf78d5`. The copy test resolves both actual paths. Do not infer a build or seat pass from that path test.

## 24 December 2026, 05:18 UTC, private diagnostic record

On the private copy derived from `0af7a02` with the two header corrections through `e492c8ecabd2ed5130ef818ea393ee80daf75ce3`, Dot reported 47/47 compile actions, 152 manifest entries, both finishes, Smoke 18/18 in 3.76 s and RoundTrip 26/26 in 68.77 s. The original character attached and detached, cycled five cameras and restored walking. Matrix failed twice before the first boarding and Views timed out before the first capture. All three failures recorded a frame-one world-fall wait, absent on the two passing runs. No private shortcut was issued. The actual private assets and logs stay local.

[Private startup](COIL_TRIAL.md) covers the candidate fix and test order. Native results above apply only to the exact earlier builds. The public Cabin Test remains the playable reference.

## Desktop configuration integrity

Dot's Win64 retest at `80cab9e5` plus [#58](https://github.com/liamjfx-source/elastic-band-man-2/pull/58) built 47 of 47 private tasks after the signed altitude fix. The two finishes compiled, then Unreal's AndroidFileServerEditor changed the trial's DefaultEngine.ini. The next launch refused the modified file. Exact staged configuration bytes were recovered in the disposable copy only. Keep local configuration and engine logs private. If the mismatch recurs, record the relative filename and stage a fresh trial from reviewed source. Do not weaken the manifest or publish device settings.

New desktop trial descriptors explicitly disable AndroidFileServer. Both Unreal invocations include the corresponding plugin-disable switch. The shipping project keeps its existing plugin policy. Verify immediately after Materials to check for other machine-dependent side effects. The public packer hashes canonical LF text, with CRLF for PowerShell, preserves every binary byte and pins ZIP member metadata. Compare the per-file SHA-256 manifest across machines first, since zlib versions may encode the same data differently. Private character files keep their original bytes.

## 24 December 2026, 07:35 UTC

The operator has added the following Windows UE 5.9 reports to main. These source revisions and modes matter when comparing captures.

- [Fitted passenger #68](https://github.com/liamjfx-source/elastic-band-man-2/pull/68) at `75aa9477c5f481343ad538cb1255f28782316222` passed a Win64 build and a five-run comparison. In the fitted pose, the aisle sole clearance was 0.02–0.03 cm, the window shoe penetrated by 0.17 cm and the cushion gap was 0.10 cm. Keep the Fitted Railway (Test) shortcut available.
- [First High Ridge connection #69](https://github.com/liamjfx-source/elastic-band-man-2/pull/69) at `dfbaa077ec5fd007aeb0f9b08fcfea9ccdcf6829` passed the build, then the cold launch refused the first landing. No transfer or purchase occurred. The separate retry at `5d2edb91a54ba9b09f1480e65b9371ab023a3118` times the stable floor check from possession. See [Connection](CONNECTION.md).
- [Cab and controls #70](https://github.com/liamjfx-source/elastic-band-man-2/pull/70) at `b6b562a2ece185f393810713fec9f521b2cd18b7` verified 175 inputs before and after. Controls 70/70 included 16 keyboard and 9 gamepad dispatches inside the running game, 6 panel targets, 2 clock changes and a protected final return. CabViews 27/27, Smoke 25/25 and accelerated RoundTrip 33/33 used Signals. Matrix 210/210 without Signals exercised all 30 station pairs. The tester reported a normal exit and no fall in all five processes. Of ten actual cab images the two ends showed the proper colours and destinations. Frame 05 in the tunnel looked washed out. A separate change at `5ecacb1261d9bd82c1fad4f3828f7a8d5557590f` needs a matched comparison.

The [66-minute 48-second return](SERVICE.md#portable-real-time-service-result-on-24-december-2026) used a portable host clock. Native Timetable, physical devices and private game footage from Film have separate acceptance criteria. No private map, character, screenshot or launcher is included.

## 24 December 2026, 07:50 UTC

[Dot’s Windows report #71](https://github.com/liamjfx-source/elastic-band-man-2/blob/8089a44e6bd43586a8520e9ae704bcd05dd88150/Design/Alpine/DOT_NATIVE_TRANSFER_ACCEPTANCE_20261224.md) supersedes the first cold start refusal for the connected copy at `5d2edb91a54ba9b09f1480e65b9371ab023a3118`. Win64 UE 5.9 passed 49/49 build actions in 171.25 s. The three materials and fitted seat animation imported. The operator verified 5,521 input files, 11,076,805,851 bytes, before and after. Original High Ridge, measurement copy and new candidate retained the same map digest.

| Observed in UE | Direct from hire | Walk to the outer gate |
| --- | ---: | ---: |
| Initial time to possession | 91.67 s | 21.91 s |
| Confirmed support on departure and return | 5 frames each | 5 frames each |
| Time to possession on return | 4.32 s | 4.14 s |
| Character walking distance | 0 m | 79.416 m |
| Railway and transfer checks | 24 + 6 | 24 + 6 |
| After two £2 fares | £8 at hire | £8 at hire |

Both scripted processes loaded Zermatt and returned to the original gate. Each reported ten railway calls using skips, ground support, camera, collision and character tick restoration, no world fall and exit code zero. Use [the player guide](PLAY.md) for the separate desktop shortcut. The running game, player wallet and production world are unchanged. Newer branch revisions need fresh Windows tests.

## 24 December 2026, 08:08 UTC

[Dot’s Windows report #72](https://github.com/liamjfx-source/elastic-band-man-2/blob/40b1d05f2cc7b41cd809c9c71d99a7b962b1da02/Design/Alpine/DOT_NATIVE_PLATFORM_FILM_QA_20261224.md) covers the isolated fitted scenic copy at `c92188553ad97a6828843d1bbc1201007ad6c25c`. UE 5.9 Win64 built 48/48 actions in 179.00 seconds. All 181 inputs verified after the three test processes exited normally.

- CabViews with Signals passed 30/30. Across the same tunnel windscreen region as #70, pixels at grey 225 or brighter fell from 6.70% to 0.20%. The operator confirmed visible track, lights and wires. Daylight means in images 04 and 06 changed by 0.02 or less.
- Platforms passed 60/60. Six A-to-B walks covered 58.1368 m across the six stations with the fitted character. The operator reviewed all 12 images and confirmed the destination change, countdown and restored control. White paint appeared faint in sun and the large display obscured the near floor. Later changes address these observations and require another comparison.
- Film with Signals passed 23/23. The Windows operator reviewed six cuts from the actual game, 96 distinct frames each. The local 1440 × 900 silent MJPEG AVI lasts 24 seconds at 24 fps. One £2 ticket, five calls and control restoration passed. This fixed-step recording cannot establish real-time performance.

The [route map](ROUTE_MAP.md), dark platform undercoats and smaller panel postdate this source. The earlier connected copy remains separate.

## 24 December 2026, 08:25 UTC

[Windows report #73](https://github.com/liamjfx-source/elastic-band-man-2/blob/ca48d30a6ce86a3a9ff9eb289b468f4d11189c80/Design/Alpine/DOT_NATIVE_ROUTE_MAP_QA_20261224.md) covers `42211dae60e741046d21daae00b9a451e42dccfc`. In a separate Woodland copy with the fitted passenger and no private village level, UE 5.9 Win64 built 48/48 actions in 177.21 s and verified 185 inputs. All six processes exited normally.

| Test | Events | Observations |
| --- | ---: | --- |
| RouteMap | 25/25 | Four actual 1440 × 900 images. Legible relief, time, altitude and stations. Train moved, selection changed, unsafe actions blocked, chart dismissed at arrival. £8 after two tickets. |
| Platforms | 60/60 | Six crossings, 58.1379 m, 12 views reviewed. Improved sunlit A/B marks. Smaller panel kept feet and floor visible. |
| Controls | 70/70 | In-process input. No physical device claim. |
| Smoke | 24/24 | Skip, exit and restore. |
| RoundTrip | 32/32 | Accelerated service. |
| Matrix | 210/210 | All 30 directed pairs. |

The #71 shortcut stayed on its own connected build. This report predates the repeat-transfer clock, right face button update and [optional High Ridge entrance overlay](ATLAS.md). Each needs separate native verification.
