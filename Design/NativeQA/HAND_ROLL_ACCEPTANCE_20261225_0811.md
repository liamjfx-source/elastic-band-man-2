# Reach and Roll Preview — native acceptance 2026-12-25 08:11 UTC

Follows #164 checkpoint. The initial witness was affected by capturing a screenshot during a timing-sensitive reach (0.88 s wall-clock stall). The final retry used simulation time and did not capture mid-reach. No production code changed between the three runs; only the opt-in QA witness.

- Real native D3D12 named adventure, 47-bone bound rig. Synthetic defeat-location fixture placed on actual checked ground; original Drop, actual player ClickAt and ordinary pickup transaction.
- Selected 361.7 cm away; visible wrist span 260.8 cm; hand and pickup no longer active after return; health 80 → 88, one absorption. No actual enemy-defeat or manual-pad claim.
- Synthetic actual W + double Left Shift input: rolled, crouched, half-height 42 cm, radius stayed 38 cm, travelled 78.5 cm; original standing collision restored. Low-ceiling rejection and physical pad not yet witnessed.
- Actual Backpack Skills selected Gathering level 1, total 6/6000, lesson and next-level/bonus displayed. Three other skill/crafting paths remain to test.
- Real day link `sky=1 hour=12.0074 seasons_requested=1 weather_running=1`; night and indoor/performance tests pending, so day and weather switches remain off.
- 116 native build actions plus three successful 4-action witness rebuilds. Final `EBM_REACHROLL_NATIVE pass=1 step=8`. Map SHA256 3356D55EAD3F666FEDBB51E9ED48206D3C673F15CFE2F581A8C168B193BF01AF unchanged.

New standalone PC shortcut **Blackwater V2 - Unified World (Reach and Roll Preview)** enables `-EBMReachHand -EBMCoilRoll` with the preceding Village Adventure options, Skills changes included. Test save moved into isolated archive; previous shortcuts, existing user profiles and map untouched. RiverSignal, DayLink/weather, free swing, M02 services and online flags held. This is a playable preview of confirmed basic movement and UI, not full low-passage or all-feature acceptance.

#163 acknowledged 219f2b826ba4b1790313f6763292d57d44b0bca2, seven original Git blobs staged. #165 remains WIP at this check.
