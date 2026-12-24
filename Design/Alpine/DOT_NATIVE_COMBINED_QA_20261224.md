# R48 — combined Classic Coil and woodland railway, native QA
24 Dec 2026 UTC • exact author-acknowledged source `743465318aad4a8a83bddc2fe00a94ac116c13b4`. Private isolated copy only.

## Build and reproducibility
Unchanged approved donor, 165 input files / 90,596,890 bytes, manifest SHA256 `12f636d38b804150a0015ade06a07a50fa0cc07bd27ee50a8c26b71aed16810e`. Canonical profile and terrain ground hashes match earlier #54. 165/165 manifest Verify before and after 3/3 paint, glass and slope local material saves; 48/48 UE 5.9 Win64 Development Editor compilation/link actions succeeded in 176.30s UBA. Android plugin disabled by author, no incidental config rewrite. No private asset or map data in repository.

## Native tests
| Mode | Scenery | Events | Test seconds | Result |
|---|---|---:|---:|---|
| Smoke | Woodland | 22/22 | 3.76 | PASS |
| RoundTrip | Woodland | 30/30 | 68.76 | PASS |
| Matrix | Woodland | 208/208 | 7.58 | PASS |
| Views | Open | 22/22 | 20.11 | PASS |
| Views | Woodland | 24/24 | 20.19 | PASS |

Five independent native processes normal exit, all INITIAL stop=0 root_cm=280000 gap_cm=2.15 and GROUNDED stop=0 stable=3 platform=1 coil=1, no world-fall event. Actual 47-bone character and 15 clips, five ride views, seated attachment and walking restoration, six-station route, 30 ordered pairs, refunds/blocked landing/early exit/empty purse tested. Woodland instances=13313 variants=6 proxies=13313, slope blend=1 vertices=249966 sky gain142. No real-time ride or performance benchmark claim.

## Visual proof
Both 10-frame 1440×900 actual game viewport tours inspected. Revised seat frame 03 shows entire head, torso, arms, hands, knees, shins and feet in a side profile without former top/bottom cropping; feet appear possibly slightly raised, not quantitatively measured. Frame 09 window view fully unobstructed by hero; frame 04 near glass has no window edge visible. Woodland retains smoother mountain texture and cooler readable cabin. Exterior sides remain dark; route scenery still provisional. Actual seat and ascent images delivered privately to Liam, not on GitHub.

## Playtest and integration status
New separate verified Desktop shortcut **Blackwater V2 - Elastic Band Man Woodland Railway (Test)** combines the previous private hero and optional woodland; all earlier shortcuts preserved. No production-world map, player save or source modification. Main ski resort connection remains blocked pending denser measured connector confirmation. The independent survey native grid previously passed the physical hire control but the access graph only connected one cell (#62); no proposed placement or world join verified. Public scenic profiling is separate pending work.

