# R48 — Dot native standalone railway QA, 2026-12-24 UTC

Status: **PASS — isolated UE 5.9 Windows trial only.** Not merged into the persistent world or released as the production game. PR #44 remains active; this receipt records the exact acknowledged snapshots, not approval of subsequent changes.

## Inputs and build
- Baseline source `e1e6fea30a0da532ffc15da0fe3c5b4cdd1bcf99`: 32 internal archive entries verified; Windows ZIP SHA256 `daee7201d4f3c10fb2b2d40cd76b3bc5f6bbf95e180a41913976af59ac084b07`. Native Win64 Development Editor 10/10 actions, 76.89 seconds.
- Detailed POLARIS 3091 source `2844d83e3b832f1c9efd418620ac34786fdbf309`: 40 manifest files verified (41 archive entries); Windows ZIP SHA256 `7e9ccac565c4363f8318d11a256e227256268e7a0f897a502d4942506922de83`. Native Win64 Development Editor 11/11 actions, 73.41 seconds.
- Canonical profile bytes restored from Git in isolated detached checkouts (Windows CRLF otherwise changed SHA). Profile SHA256 `f0ad88e9e4085b1c62f9fc90b93117f19c727acf3174557b703ac1769ddb9c7f`; 16 terrain tiles, 24 seams, 16,265,089 heights; ground SHA256 `ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25`, 249966 vertices / 498922 faces.
- Detailed POLARIS.r48v SHA256 `2b4409bec77d6723242553b6d43e5abc6f9b3d655cf43809d4ea754486531c61`. Both generated materials saved, commandlet exit 0, zero errors/warnings, 208.42 seconds. Native material generation required `-AllowCommandletRendering -d3d12 -sm6` instead of NullRHI; no author source changed.
- Runtime stock: unit 3091, 27 groups, 329224 faces, glass=1 paint=1; fixed geometry=33887, 18 batches, 12 walkable landings, six stations (route length 9393.29m). Light comparison: train=1176, batches=73, 12 walkable landings.

## Native runtime acceptance
| Trial | Mode | Result | Expected events | Simulation time |
|---|---|---|---:|---:|
| Baseline Light | Smoke | PASS, process exit 0 | 12/12 | 3.76s |
| Baseline Light | RoundTrip | PASS, process exit 0 | 20/20 | 68.76s |
| POLARIS glass+paint | Smoke | PASS, process exit 0 | 13/13 | 3.76s |
| POLARIS glass+paint | RoundTrip | PASS, process exit 0 | 21/21 | 68.78s |
| Light comparison in detailed project | Smoke | PASS, process exit 0 | 12/12 | 3.76s |

Both round trips reached ten arrivals over six stations and paid £4 from the temporary £12 purse. The native checker verified doors open at speed zero, intermediate stops, reversal, camera cycling, moving exit interlock, and passenger restoration. Tests are accelerated scripted trips, not real-time ride-duration evidence. The native screenshot at Zermatt verifies the detailed carriage doorway and accessible seating; interior exposure is visibly bright and requires visual tuning. No separate claim of exterior/chase visual QA or production hero seating is made.

## Handoff
A separate local shortcut, **Blackwater V2 - Gornergrat POLARIS Railway (Test)**, points to the isolated tested project. The main game/editor were left closed. All original native artifacts and logs are retained privately. No private map, native binary, licensed marketplace art, or private screenshots included here. Existing world and V1 unchanged. Integration with the production hero, persistent High Ridge location, ticket currency, route alignment and native in-world verification remain pending the author's explicit completed copy-only integration handoff. No moving PR #44 merge based on this receipt.

