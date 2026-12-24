# R48 — cabin lighting, all-pair travel and native visual proof
24 December 2026 UTC • Dot native Windows QA • standalone trial, not production-world integration.

## Pinned inputs
Author's explicitly acknowledged source `0af7a0222c9cc454e99debf5f1f5e4c22e2292c8` (PR #44); 47 archive files, 46 manifest data files verified, Windows archive SHA256 `986b4ef66b155b24c910192abf7d5c09d1c9b71b5245911add519f88d1f806cd`. Ground raw SHA256 `ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25`, profile SHA256 `f0ad88e9e4085b1c62f9fc90b93117f19c727acf3174557b703ac1769ddb9c7f`; fixed Windows EOL in author's revision reproduced both hashes without manual changes. Win64 Development Editor build 11/11 actions, 80.36s Unreal Build Accelerator. Both local material assets generated and saved, process exit 0.

## Scripted UE runtime tests
| Mode | Cabin | Result | Expected events | Test time |
|---|---|---|---:|---:|
| Smoke | Aisle | PASS | 14/14 | 3.75s |
| RoundTrip | Aisle | PASS | 22/22 | 68.76s |
| Matrix | Aisle | PASS | 136/136 | 7.68s |
| Views | Original | PASS | 18/18 | 20.35s |
| Views | Aisle | PASS | 18/18 | 20.35s |

All five native processes exited normally. Matrix recorded 30 ordered pairs, refund=1, blocked=1, early=1, denied=1, paid=64, balance=0, restored=1. RoundTrip verified ten arrivals, six stops, £4 fare and player restoration. Both photo runs recorded 10 unique actual 1440×900 PNG viewport frames, one £2 paid journey, five arrivals and walking restoration. The author supplied the automated tests; Dot ran and inspected them natively. No real-time ride performance claim.

## Screenshot visual review
All 20 native frames examined. Aisle profile has eight fitted lights (original six); doorway, ceiling and tunnel visibly improved. Quantitative comparison from identical viewport frames: central doorway region above HUD (x=320:1120,y=0:630) mean luma 203.22→158.36; near-white RGB minimum >=245 24.36%→0%. Tunnel frame whole-image near-white 5.01%→1.31%, mean luma 154.06→149.12. Aisle remains legible and balanced. Four views show cabin, window/scenic seats and exterior tracking at platforms. Exterior train sides remain dark and the landscape is bare and visibly faceted. Scenery, exterior lighting and full production join still need work. Selected native screenshots delivered privately; no private images uploaded to GitHub.

## Handoff
New separate desktop shortcut **Blackwater V2 - Gornergrat Railway (Cabin Test)**, defaults to the Aisle configuration. Earlier #54 shortcut preserved. Existing main game, maps and saves untouched. Private Classic Coil passenger integration separate: original staging refused the published smoke adapter's extra two read-only methods, reconciled strictly by PR #55; initial private compile found C1083 for module-relative includes; two-line correction also in PR #55. Private test is pending at this receipt. Site survey exact verified map SHA256 `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`; no matching independent current copy exists yet. No station placement or join approved. No merge of moving PR #44. No third-party or private binaries.

