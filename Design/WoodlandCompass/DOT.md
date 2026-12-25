# A live guide in the existing player HUD

V2-019D uses the #90 guide and #106 card in the joined #123 adventure. The manual tutorial already has real bindings, availability, recovery steps, milestones, shop decisions and reach checks. The polished HUD hides its Slate tracker and normally shows a shorter list of lesson names. This change gives that same card access to the underlying view. It keeps the current button row, pointer bounds, journal, pause owner, progress and native controls.

## Place in the separate candidate

1. Keep the latest native donor, existing #106 HUD plus polish and #114 profile. Finish the #123 menu integration first. The later #123 head 2bb768b5 adds only a staging note over cdd54cb2. Retain all later private changes. This is independent of Meridian and the held free swing.
2. Put Source/ElasticBandManV2/WoodlandCompass beside the guide. Reconcile Tools/WoodlandCompass/after_123.patch in the duplicate. The six public text anchors are listed in HOST.json as SHA-256 of UTF-8 LF source. The two untouched guide files derive from #90. EBMStartMenu.h, EBMStartMenu.cpp and EBMWoodlandGuide.cpp use the published #123 joined menu. EBMPlayerHUD.cpp uses the two #106 overlays. For any differences transplant the named functions or small insertion sites and keep the current host. No EBMWorld, map, save-format or input changes.
3. For the optional card use `-EBMPlayerHUD -EBMWoodlandCompass` alongside the existing `-EBMStartMenu -EBMJourneys` and the normal guide and player options. Turn tutorial hints on in the existing menu. Keep the #114 switch if enabled. Without the compass option the existing HUD card remains. The corrected guide copy and reminder before the final reload apply whenever these source edits are present.
4. Use the real #90 bindings. One tagged PlayerStart needs both `EBM_WOODLAND_013C` and `EBM_ID=player.start`. Each guide node needs its unique `EBM_BOUND=` ID and correct kind from EBMWoodland::Bindings. Duplicate, missing or depleted nodes cannot supply a valid direction. Keep the existing #123 hero, progress bridge, lessons, skill and profile callbacks. No map coordinate or arbitrary same-kind actor is used as a substitute.

## What the player sees

The arc counts the actions the journal has already recorded. The arrow points in the camera-relative horizontal direction of a live objective. It gives straight-line guidance and cannot route around buildings or certify an elastic landing. In reach, blocked, above, below and waiting have text states. A tick is accompanied by a label. The guide accounts for a depleted resource, a missing ingredient, a pursuit or a lost bundle. With the Xbox layout the interaction hint uses Y and combat uses X. The original layout keeps X for Use.

A click on the visible guide opens the existing journal. Back or Resume stays under the real pause rules. Manual recipe tracking can survive hiding the tutorial. With just a tracked recipe showing, a click opens Backpack at Recipes. With both showing the instruction and journal take precedence. The lower line shares earned milestones, skill messages, pinned stock and the current status. The journal retains the full text at narrow sizes. There is no new gamepad binding. The current controller can reach the journal through Pause.

The final Reload lesson checks new Journey changes, backpack practice, actual stack counts, six skill XP values, money, unsecured loot, bands and starter axe state against the loaded or last successfully stored adventure. If changed it suggests settling and saving first. The comparison neither saves nor restores anything. It ignores walking, camera and recharging energy. It never blocks the player's own confirmed reload or changes the profile policy. A failed save cannot advance its baseline.

## Acceptance and fallback

Dot owns native compilation, fit, guided play, aim and touch priority, profile reload and deployment. Keep guides hidden during modal activities, respect every current busy check and preserve the existing save confirmation. The card intentionally follows the existing availability rules. Back out by omitting the six integration edits and the three sources on a clean duplicate. Existing profiles and saves are unchanged. No test, UE run, screenshot or native work by Astra.
