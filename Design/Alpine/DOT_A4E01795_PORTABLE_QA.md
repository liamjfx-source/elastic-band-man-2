# Dot railway acceptance: portable checks, 24 December 2026

Author handoff: [PR #44](https://github.com/liamjfx-source/elastic-band-man-2/pull/44), exact Git commit `a4e01795248303a942369d6e4e3620b5f3dc9097`. The active Windows showcase was left untouched while a separate Linux checkout ran the source-only tests. No private assets, executable, map, save, source changes or production deployment are included in this receipt.

- GCC 14.2.0 C++17, warnings-as-errors, assertions enabled. All **38/38** cases in `Tests/Alpine/run_portable.py` passed, including seven simulated 5× returns, protection (50,604 checks), 30 station pairs, map/controls, transfer, full terrain and train geometry. Exact source and data hashes and each result are in [`dot_portable_checks_a4e01795.json`](dot_portable_checks_a4e01795.json).
- Independently generated public terrain: 249,966 vertices, 498,922 faces; POLARIS: 329,224 faces; forest: 13,313 positions. Original source unchanged.
- Two separate scenic archive generations each contained 81 files, 9,327,381 bytes and identical SHA-256 `f9e7ec6c489fe599b21160673ae744e2af0005f24c7a96971cfda9ab84b39dac`. Byte comparison and ZIP integrity test passed. Archive not included; reproduce using the author instructions at the pinned commit.

## Open acceptance

The tests did not start Unreal, play physical camera input, measure a true wall-clock return, or run the PowerShell delivery/preflight parser (not installed on this host). All remain required on a free native PC slot. The latest #44 Service owns Fast5; do not stack the older #74 Tick multiplier when porting the separately verified mouse/wayfinding/showcase changes. Verify main-world return and the hospital interior layout independently before promotion. This receipt is documentation, not approval to merge #44 or #74 or change the currently running game.

## Windows parser follow-up (24 December, 15:00 UTC)

On the Windows host, fetched the exact public files from `a4e01795` into a dedicated source-only scratch folder; verified their Git blob SHA-1 values before use. PowerShell 7.6.9 parsed the four changed scripts without errors (Measure-R48Runtime, Measure-R48Site, Check-R48Log, Run-R48). Python 3.13.17 executed the seven original synthetic log suites using the actual PowerShell interpreter and the pinned Check-R48Log.ps1 blob `da17d9c310774d5a4da2d6cf833696b2b8a4130a`. All seven exited 0:

| Synthetic fixture suite | Passed |
|---|---:|
| Cab optics and images | 22 |
| Controller events | 27 |
| Platform / ramps / walking chart / payment | 114 |
| Panorama and images | 55 |
| Profile integrity and statistics | 17 |
| Route chart / input / tickets | 24 |
| Timetable | 15 |
| **Total** | **274** |

These are synthetic positive and negative parser fixtures, not gameplay, hardware input, actual frame measurements or native acceptance. The Windows game was responsive before and after; no map, live source, editor, launcher or save was modified. The complete packaging/preflight execution, native #44 UE build, real 5× journey/return and physical acceptance remain pending. The earlier Linux-host limitation is superseded only for these parser checks.
