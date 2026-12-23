# Astra 6.3 recovery, 23 December 2026

Restored the exact authored source edits and tests from the 08:44–08:59 UTC Codex session, including its three shop-art helpers. Base is PR #34 commit 80b5ad9. Original binary exports (Lamps and Interior) were not attached or pushed before the usage limit; this is a recovery branch, not a release.

The session reported nine Interior meshes (52,804 triangles) and one ShopPendant (8,812 triangles), a 2048x1024 shared Interior atlas and the pendant's four maps. It passed its five Interior verification tests and three display tests. Those are historical receipts, not independent tests of these recovered files.

To finish, rebuild on Blender 4.3.2 and regenerate verified Lamp sources from the seven original provider size/MD5 pins in `Art/Storefronts/pendant.recovery-pins.json`. Record newly verified SHA256 in pendant.json; run the original pendant.py generator with that external cache. Export via `blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Interior`. Rerun all relevant tests and record checksums. Never change the previously delivered three atlas families or duplicate native shop dressing. Native import and placement remain separate, unverified steps.

## Rebuild completed

Rebuilt all ten assets in Blender 4.3.2 / the original Python generators. The nine Interior meshes total exactly 52,804 triangles and the pendant exactly 8,812, matching the interrupted session. All seven official CC0 lamp input files matched the recorded provider MD5 and byte lengths; computed SHA-256 pins are now included. The original Fittings, Service and Stock manifests still validate. 5 interior tests, 13 fit tests and 3 Blender display tests passed independently. Native Unreal import, material setup, placement and playtest are not yet performed. Existing native maps and live build remain untouched.
