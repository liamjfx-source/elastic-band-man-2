# Dot railway acceptance: portable checks, 24 December 2026

Author handoff: [PR #44](https://github.com/liamjfx-source/elastic-band-man-2/pull/44), exact Git commit `a4e01795248303a942369d6e4e3620b5f3dc9097`. The active Windows showcase was left untouched while a separate Linux checkout ran the source-only tests. No private assets, executable, map, save, source changes or production deployment are included in this receipt.

- GCC 14.2.0 C++17, warnings-as-errors, assertions enabled. All **38/38** cases in `Tests/Alpine/run_portable.py` passed, including seven simulated 5× returns, protection (50,604 checks), 30 station pairs, map/controls, transfer, full terrain and train geometry. Exact source and data hashes and each result are in [`dot_portable_checks_a4e01795.json`](dot_portable_checks_a4e01795.json).
- Independently generated public terrain: 249,966 vertices, 498,922 faces; POLARIS: 329,224 faces; forest: 13,313 positions. Original source unchanged.
- Two separate scenic archive generations each contained 81 files, 9,327,381 bytes and identical SHA-256 `f9e7ec6c489fe599b21160673ae744e2af0005f24c7a96971cfda9ab84b39dac`. Byte comparison and ZIP integrity test passed. Archive not included; reproduce using the author instructions at the pinned commit.

## Open acceptance

The tests did not start Unreal, play physical camera input, measure a true wall-clock return, or run the PowerShell delivery/preflight parser (not installed on this host). All remain required on a free native PC slot. The latest #44 Service owns Fast5; do not stack the older #74 Tick multiplier when porting the separately verified mouse/wayfinding/showcase changes. Verify main-world return and the hospital interior layout independently before promotion. This receipt is documentation, not approval to merge #44 or #74 or change the currently running game.
