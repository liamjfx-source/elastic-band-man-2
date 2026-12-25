# Working with both hands

V2-010G adds a short Classic Coil performance after each accepted action. The ordinary button, the existing world node and the recipe transaction still decide the result. The blade reaching a tree is a visual beat. A player may leave immediately, even midway through that beat.

| Success in the connected game | Movement | Prop in the same pose |
|---|---|---|
| Get a log by hand | Reach, pull with both hands, spring back | None |
| Get a log with the starter axe and Basic axe in the bag | Raise both hands on the haft, bring the edge down, rebound | WoodAxe |
| Get stone by hand | Bow and scoop | None |
| Get stone with the Stone sieve | Dip the basket, lift, shake the stones across the open weave | RiverSieve |
| Get scrap by hand | Sweep the right hand at the pile | None |
| Get scrap with the Salvage magnet | Aim the two poles, extend, pull in | LoopMagnet |
| Saw logs successfully | Lift a bound pair of boards in both hands | FreshTimber |
| Make the first axe or finish a recipe | Hold the work steady on the left and tap twice on the right | BenchMallet |

## Private candidate for Dot

1. Start from the connected native hero with #110 including Dot's approved existing-anchor hang, #113 BandShot, Snowline, #135 and the #145 Adventure Book. Keep the newer native Village Join #155 changes when present. Do not apply #148 again on #155. The 47-bone rig in Tools/ClassicCoil/skin.py supplies the hand, middle and ring bases on both sides. Preserve all existing clips and the animation proxy.
2. Copy only the four new files in Source/ElasticBandManV2/FieldHands. Install one matching CoilStretch header diff in Tools/FieldHands. Use after_153.patch when the joined hand and roll layer is present, including #153 at fc9b57b03ccdb8ca15c8da191179cdf7de587629. Otherwise use after_135.patch against the native wall spring host. Never use both. HOST.json lists normalized source references, including the earlier #145 workshop. Retain all later native differences. The added palm rotation runs inside the ordinary two-arm branch only. The separate hanging and curling branches are unchanged.
3. For the two private EBMWorld files, use Python 3.10+ with `python Tools/FieldHands/host.py PATH_TO_COPY PATH_OUTSIDE_COPY/field.patch`. The emitter reads the copy, refuses ambiguous anchors and only creates a fresh private diff. Review locally. Keep the include before the generated header, Cancel at the start of CancelElasticPowers, Worked after the successful Gathered call before depletion, and Worked immediately after the Crafting XP award inside each of the two successful station paths. Never publish that diff or move a hook into a failed attempt. Keep #153's boarding guard at the actual Use path.
4. Apply bench.patch once in Workshop/EBMWorkshop.cpp. Preserve #155 home eligibility, any #151 carry changes and #154 portable bench and stock changes. Only the successful Make transaction calls Crafted. Trades, errors and menu previews have no tool receipt. A closed or interrupted action can lose its visual without affecting items.
5. Use only forms.py and materials_editor.py from #104 at 3843b8a736fe376f4d3a74446e413ceb8fd020ef in a sibling Tools/Meridian folder. In the isolated editor copy with Geometry Script and Python enabled and play stopped, run Tools/FieldHands/import_editor.py. It checks the source identities and requires a fresh /Game/Generated/FieldHands/H01. It creates five original mesh packages and one material. The district, city service and map are independent of these two geometry helpers. Include H01 in the candidate cook for soft loads. A partial library must be left alone. Retry in a fresh copy.
6. Keep the current unified stretch and Adventure Book settings. Add only `-EBMFieldHands` for a private playtest. Omission disables the new work. `-EBMNoStretchPose` also suppresses it. No dependency on enabling free swing, weather, HomeRide, city services or online play.

## Native acceptance still needed

Check a real successful tick and an unsuccessful attempt for each station, including one and five recipe batches. Match the item delta, the original XP and interval, a final depleted target and immediate movement. Check the grips from the side on the actual mesh, including the last short gather interval. The visual reads the time already assigned by the real scheduler. Work uses a short independent 0.8 s gesture at stations. Very fast repeats replace the previous gesture. No delays are inserted.

Confirm that an accepted shot, a seat, a ski, a roll, ledge contact, another target, a profile change or walking away clears the old tool. Keep the two hands on the approved ledge and preserve the real shot and the face. The game thread reads the hero and limits wrists against the scene. The worker receives only its pose snapshot. The prop follows evaluated palms after the mesh tick. Missing geometry falls back to bare gathering or skips the station prop. Missing fingers, a changed pose owner, an obstructed tool head or a bad measured span can suppress the visual. There is no prop collision, root motion, additional inventory grant or new input.

For rollback omit the flag or return to the untouched candidate. Remove only this addition and its reviewed hunks in a copy if a source rollback is needed. No migration or personal profile action is required. Astra supplied source only. All import, compilation, fitting, play and deployment remain with Dot.
