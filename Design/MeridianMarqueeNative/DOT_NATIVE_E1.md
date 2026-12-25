# Meridian Marquee E1 | native acceptance (25 December 2026)

## Scope and exact dependencies
- Original Astra #198 `847b7aea2e3a9f76c494255e7c8721c4205d755f`, merged main `5378c24ead2f51160017c5a8cf7dd33929268b2f`.
- Road #197 `f4789e3ae8fa1fa860b24867fb0d202e5cdec99c`, merged `eb71d27ccb75ee745143a8336b0739a3add63a06`.
- Exact F2 parent SHA-256 `8ca060050aff4c2869556a82aa58d613b1d4d15da988b934a1a6d7e1c601a62f`. P02, S1, C1 and F2 rehashed unchanged after final runtime checks.
- Private pack SHA-256 `4040fc054a820ba14581802dfc2d35249c4e9f33a8dad075d06582ca7b1aabc8` (168 frontages, 23 art cells, 1,521,068 triangles).
- E1 child SHA-256 `9832ea8344ebe1c19b6b372fc6af0ca365dc2fe71b6192812f0a0aec7d64f502`. 24 road and one Cycle local PBR material assignments. Retained original mesh identities and BlockAll profiles. All private Unreal packages/assets remain local.

Apply the generated native atlas patch to the private F2 source only after the exact hunk matches. Place MarqueeNativeQA.inl under MeridianFuture, apply native_e1_host.patch and native_exposure_e1.patch. All prior map gates are retained. The named E1 normal launcher uses the existing `-EBMDynamicDayNight` flag in addition to the previous F2 flags; the native camera tests are NOT included in the normal launcher. No additional clock, per-lamp actors or per-lamp ticks. Only E1 PC uses its bounded 8-to-12 beam pool and 7,800 lumen street maximum with 15.5m attenuation; E1 Meridian outdoor camera caps night compensation at -5.8 instead of -3.5, not inside shops, Zermatt, other districts or older maps. Mobile still uses emissive surfaces only; native mobile performance is not yet measured.

## Actual UE 5.9 D3D12 acceptance
- Native import of the source pack + road material: complete; isolated source map hashes preserved. Two pre-existing third-party FireSafety Blueprint missing Hint errors gave commandlet exit 1, but both install and road receipts completed, and no new material shader errors. Full native builds and subsequent gameplay both returned 0.
- 23/23 artwork groups noncolliding; 24 Road + one Cycle override active; actual existing clock and 8,082 mount rows verified. The light owner is unique.
- 168 frontages across 26 streets, 137 facade displays, 21 roof displays, 49 directional bearings, 34 blades, 1,242 new head visuals, 215 gallery displays, 12 crossing approaches, 344 cornices. All source art is decorative, no new playable services.
- 1,271/1,271 door sweeps; 6/6 named shops; 1,736/1,736 physical fixture pawn-block and floor probes; actual player walked 1,254.7 cm into the checked shop. 964 P02 owners, six maker groups, 138 street-room groups, 112 old blocks remain retired.
- Atlas: 3,030 road features, 1,277 building features, six named shop markers. Zermatt static 8/8. Helix 2537/2538, helix sweeps 2536/2536, Sky Garden walk 790/790; the known terminal helix miss and original junction lip remain separate.
- Matched actual native screenshots at Fold and Fly / Viaduct Street, Meridian Way, Pearl Ring, clock hour 12 and 22. Outdoor player exposure -9.50 and -5.80 respectively. Night street beam witness: 2 at Fold and Fly (13,596.4 lm combined); 2 at Meridian Way (15,600 lm); 4 at Pearl Ring (22,484.7 lm). These are live direct beam readings, not extra actor counts, not a lux measurement. All six actual screenshot captures completed. Earlier under/overexposure was corrected in the actual local camera rule before promotion. Final QA exit 0.
- Normal launch flags plus disposable test only: actual Start Menu/HUD/Journeys new named profile succeeded with `new=1 sequence=2 log=3 xp=12 book=1`, native exit 0. Two disposable save files; normal player save directory remained absent. No active user game closed.
- Previous F2 launcher and map remain the rollback path. The separate E1 scale and material source is a first streetscape visual pass, not a claim of completed transport, traffic, full district gameplay, full helix clearance or mobile optimization.

User received actual daylight photographs; final nighttime screenshots will accompany the E1 playable shortcut. Public repo contains source and receipts only, not restricted art or native map data.
