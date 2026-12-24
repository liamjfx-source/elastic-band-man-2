# R48 — Woodland scenic native QA
24 December 2026 UTC • Dot • isolated public visitor trial, not persistent-world integration.

## Reproducible source
Pinned `80cab9e5b2e653eccc091fd3db5c8939ebc3af7c` plus exact source-only PR #58 `13d6bf3e35dd179d5b300799ddf1a692311af622` and PR #60 `aa4174219378d2498eacbd02ede68b65427fb387`. First scenic build 12/12 but Materials failed at Noise input `Position`. Transient UE material introspection returned `World Position` and `FilterWidth`; native connection with default output to `World Position` true, old input false. One-line correction, fresh isolated repackage.

Clean scenic Windows ZIP 60 entries / 59 manifest files, SHA256 `bc4bba3d34864bb9caffa8ffda9ae113b72ba12e3e893e6a63e7fddf8d101582`. Ground and profile retained canonical hashes from #54. Win64 12/12 compile/link, 79.28s UBA. All three native finishes saved (paint, glass, slope). Exact canonical config restored after incidental engine-editor-generated settings append, no manifest edit or generated secrets retained publicly.

## Native tests
| Mode | Scenery | Events | Runtime | Result |
|---|---|---:|---:|---|
| Smoke | Open | 14/14 | 3.76s | PASS |
| Smoke | Woodland | 16/16 | 3.76s | PASS |
| Views | Open | 18/18 | 20.36s | PASS |
| Views | Woodland | 20/20 | 20.41s | PASS |
| RoundTrip | Woodland | 24/24 | 68.76s | PASS |
| Matrix | Woodland | 140/140 | 7.66s | PASS |

All processes normal exit. Each woodland test emitted `FOREST instances=13313 variants=6 proxies=13313` and `SLOPE blend=1 vertices=249966 skylights=1 gain=142`. Both 10-frame view tours verified unique 1440x900 native captures. Unchanged all-pair fares/refund/hold/early/denial restored. No continuous frame-rate benchmark or manual real-time ride claim.

## Visual review and deployment boundary
All 20 frames examined. Woodland terrain visibly smoother, snow grain and colour transitions improved; in the sampled tour a few actual trees appear at Riffelalp frame 06, not a dense stand close-up, despite the validated placed instance count. Upper alpine high stations are above the tree line. Exterior train sides still dark; some improvement in bright red paint readability and platform surround texture. Cabin cooler blue than Open but readable, no gross overexposure. Optional scenic work remains visually unfinished; more native route framing and scenery needed.

Separate Desktop shortcut **Blackwater V2 - Gornergrat Woodland Railway (Test)** includes actual woodland flag, public test visitor only. Private seated hero variant was separately validated and published as #59; it does not include the optional scenic layer. Existing production game, maps, saves and prior shortcuts untouched. Site editor-commandlet no-hit control refused; separate acknowledged runtime survey pending. No production join, source branch merge, private maps, binaries or screenshots included in this receipt.

