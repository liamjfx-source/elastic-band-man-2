# H01 Meridian developer map native handoff

**Source archive; native candidate verification in progress.** Based on main 730fdfb18af71fb9d8d47ab001521f7fbe91028a and the separate private H01 preview following #203–206. Preserve player profiles and original release. Dependencies: Astra #207 at 95e5163e4b4de65fd4592d57b5ddb0669358a757 and exact previously admitted H01 geometry SHA-256 8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50. No map, audio, Fab assets, game binaries or saves are included.

## Native fit

From the separate native host root containing Source, apply `Tools/MeridianDevAtlas/H01DevAtlasNative.patch` (actual combined tested change from the #206 host). Apply `H01AfterglowFitted.patch` **instead of** #207's generic `H01Native.patch`; it preserves the active Zermatt trim predicate. Copy the four exact #207 includes (H01Camera.h, H01Night.h, H01Road.h, H01Spine.inl) into Source/ElasticBandManV2/MeridianFuture. Use git apply --check before applying each delta. Do not bake or save the private level.

The normal atlas pin still works without developer teleport. The new city is recognized via collision-backed original civil surface tags (ground, road, paving, cycle) rather than a blanket rectangle or guessed height. Actual confirmation retains walkability, static geometry, capsule overlap and four support checks. Developer pins do not snap to a landmark in Meridian. The existing pre-city and alpine terrain paths remain in place.

## Native receipt — 25 December 2026, 19:50 GMT

- UE 5.9 Windows D3D12 full build 137/137, subsequent witness build 5/5 passed.
- Runtime map smoke, existing no-profile QA: real expanded-map select + confirm landed Relay Works and Rain Market, grounded. H01AtlasQA2.log SHA-256 dcafffece840897061a99bc797defe8b8fdf0fc01d8ef39ad74c687a59333875.
- Fresh actual disposable profile, same map click-confirm flow: water and void rejected; Relay Works (133695.141, -51338.503, 92.150) and Rain Market (181638.376, -97634.645, 92.150) arrived and settled; actual broad roof at (132867.500, -30391.000) rejected; old approach (133343.614, 19623.739, 943.712) still succeeded. H01AtlasQA3.log SHA-256 936491d319b192897176045998026b089b0a97ae87fa868580e0c9636680a4e3. Actual #203–205 service gates admitted and shop counters appeared after arrival; no new passenger purchase exercised in this test.
- Normal mode pin-only and Zermatt regression remain to be confirmed. Existing release remains unchanged.
- #207 before/after night/day actual player camera witness in progress. Test `-EBMUnifiedAtlasSmoke -EBMH01AfterglowSmoke` with an isolated new profile; comparison `-EBMH01LegacyNight`. Do not include QA flags in live launchers.

Dot owns native QA and release. Do not claim deployed until screenshot inspection and native gate checks complete.
