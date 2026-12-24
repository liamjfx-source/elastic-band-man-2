# Native railway route map and compact platform HUD — 24 December 2026

Exact source `42211dae60e741046d21daae00b9a451e42dccfc`. Fresh isolated fitted Woodland no-map candidate; existing High Ridge connection is separately pinned at 5d2edb91 (#71) and is not affected. 185 exact inputs / 91,310,491 bytes; Windows UE 5.9 build 48/48 actions 177.21 s; three local materials and fitted clip import; Verify before and after material generation and final Verify all passed.

## Bounded native results
| Mode | Event sequence |
|---|---:|
| RouteMap | 25/25 |
| Platforms | 60/60 |
| Controls | 70/70 |
| Smoke | 24/24 |
| RoundTrip | 32/32 |
| Matrix | 210/210 |
All six exited normally, no world-fall hold. Matrix again covered 30 directed station pairs; no continuous real-time timetable claim.

RouteMap actual receipt: relief 1024 pixels, 5500 metres, six stops. Four unique 1440×900 viewport images captured at Zermatt, uphill 5389.43 m, summit 9393.29 m, then downhill 3903.00 m. Two keyboard, two gamepad menu dispatches, nine pointer pairs, one cancelled drag, two blocked hidden actions, ten calls, £4 fare, £8 return, walking restored. Map open on approach dismisses under ordinary arrival handling. The four native images are clear: relief, 100 m contours, tunnel dashes, stop names, altitude, duration, yellow destination and mint moving train dot are legible. Uphill/downhill selection correctly changes highlighted destination and guidance.

All six real deck crossings passed 5813.79 cm total, twelve unique actual images reviewed. Darker outlined ground markings and contrasting A/B signs now visible in direct sun. Compact top-left HUD exposes the floor and shoes; full board countdown remains legible and return end changes to Zermatt. Six fares, £12 consumed, ten calls and restored state. Exact physical controller and narrower manual viewport are not covered by these in-process scripted 1440×900 tests.

## Integration boundary
Keep railway chart as a context view of the existing unified atlas when someday merged; no secondary persistent map or global control override. Preserve B map access off-gate, bare-ground clicks inert and actual controller/manual checks before live integration. Existing connected test shortcut works but does not include this new chart. User explicitly requested opening their successful earlier High Ridge Connection test on their PC after the short tests. It was launched separately, and the native slot is now reserved for user play. No production deployment or user save changes. All private screenshots and original assets remain local unless deliberately shared with the owner.

