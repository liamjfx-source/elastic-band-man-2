# Woodland tutorial • V2-019C

Liam's second task is the optional, hands-on introduction in the current expanded Woodland game. This change builds on the #25 event journal and the local adventures in [#78](START_MENU.md). It does not create a new map, add a second XP system or change player controls. Dot owns all staging, builds, testing and native evidence.

## What the player practises

| Lesson | What earns progress | What the guide follows |
| --- | --- | --- |
| Explore camp | Ground movement under player input | The player's actual movement |
| Elastic launch | A charged jump or accepted aimed launch followed by upward flight | The existing launch action and movement component |
| Gather a log | A successful log pickup | Nearest available bound fallen log |
| Collect three scraps | A pickup that brings the pack to at least three scrap | Nearest available scrap pile and current quantity |
| Mill the log | A successful sawmill transaction | Tagged mill and logs in the pack |
| Craft a basic axe | A successful workbench transaction | Two timber and three scrap, then the bound bench |
| Equip your axe | The player equips an owned axe | Existing equipment flag |
| Land a hit | Positive damage | Target, actual range, cover and remaining bands |
| Win a fight | A defeated enemy | Live Failed Experiment and its respawn |
| Secure your loot | Successful shop transaction with valuables or bundles at risk | Bound Woodland shop, balances and pursuit |
| Mend your bands | A real bundle heal while injured | Health and secured or unsecured bundles |
| Save progress | Verified write once the eleven gameplay lessons are complete | Existing save rules and chosen adventure |
| Reload at camp | Restore of that saved journal | The original player start and the existing confirmation |

## In the game

Start a new adventure with Starter guide on, or continue a save. Use Pause and choose **Starter guide** to review the current action. **Lessons and skills** lists all thirteen earned, upcoming and open milestones alongside the six current skill levels. **Show hints in play** controls the overlay independently of progress. F5 remains available in the donor. The setting is stored at the next successful save.

A closed diamond locates a target. A double chevron gives its direction when it is off screen. A distance, an In reach label or a Blocked label provides another cue. The guide scans bound actors when the adventure opens and retries missing targets at most once every four seconds. Live directions use one camera projection. Lesson text and range checks update up to eight times per second during ordinary play, with immediate refresh on an earned action. The overlay accepts no pointer input and hides during the atlas, settings, other activities and rides. The completion message clears after seven seconds.

Keep normal movement, camera and interaction. Walk with WASD or the left stick. Hold Space, A or Jump for more than 0.4 seconds, then release. The existing aimed stretch also qualifies. A valid launch request arms a private, transient observation. Require upwards airborne movement above the launch position. The 10 cm and 1.5 s observation thresholds affect the tutorial only. No impulse or trajectory is modified. Select real nodes to gather, process, craft, attack or secure loot. F9 equips the axe and H uses a bundle. The guide also exposes those two actions for a pad or touchscreen when relevant. It resumes the world before dispatching the original action.

## Ground rules

Use the current native controller and the #25 journal's earned bits. The route is advice. The player can leave, do activities out of order and resume. When a recipe has already consumed its materials, the completed lessons stay earned. If the player needs more materials or loses unsecured loot, the guide points back to the relevant resource or encounter. It never attacks, teleports, grants items, changes XP or consumes a healing bundle automatically. Saving and loading always use the player's existing adventure.

The tracker uses the runtime `EBM_BOUND` identifiers from `EBMWoodlandRules.h`. It excludes decorative objects and duplicate bindings. Depleted resources give way to the next available source. Where all are depleted, use their actual respawn timers. The final return target is the unique tagged `player.start`, which is the point the save loader checks within 300 cm. No navigation mesh, satellite map, historic layout or fixed coordinates are needed. Directions are bearings, not guaranteed paths.

## Source and native dependencies

* `Source/ElasticBandManV2/EBMWoodlandGuideRules.h` selects the next useful activity from the journal, current health, inventory, combat and save readiness.
* `Source/ElasticBandManV2/EBMWoodlandGuide.h` and `.cpp` resolve the real actors, action hints, resource timers, quantities and feedback.
* The integrated overlay comprises `EBMWoodlandGuideView.cpp`, `EBMStartMenuGuide.cpp`, scoped extensions to `EBMStartMenu.h`, `.cpp` and `EBMStartMenuView.cpp` and the two files under `Tools/NativeQA/StartMenu`. The new menu takes over the small legacy hint block only when its guide exists. The legacy path stays in place for other launchers.
* Retain the current native Classic Coil character and the [private asset receipt and build instructions](START_MENU.md). No new art, content packages, licensed files, travel shortcuts or world generation. Use the current private expanded map receipt. Preserve the latest mouth correction from main `da4d6cbe88155446c84bf5cdd9e30a8a4be8d278`.
* This is a source candidate stacked on #78 at `dfddf61efa74e180594c3f7bdece73ac1b24e6dd`. Discard the private duplicate to roll back. Do not change the live launcher or personal saves.

## Dot's private build

Use [the #78 instructions](START_MENU.md#native-handover-to-dot) from this branch against a fresh private duplicate with the #25 hooks and current Classic Coil assets. The included staging tool produces a combined #78 and #79 overlay in a new directory. Stage it once. Do not first apply the older #78 overlay. Require the current private Windows controller and aimed stretch implementation. Any unmatched hook needs reconciliation against the donor, never wholesale replacement.

Use the current expanded map receipt and launch with `-EBMClassicCoil -EBMAdventure -EBMStartMenu` alongside the documented normal controls. Keep all showcase, cash, dev travel, scripted input and smoke switches out of this candidate. No dependency on any old concept map.

## Evidence status

No author tests, staging run, native build, captures or gameplay acceptance. Keep native verification and merge approval with Dot. A source checkpoint by itself is not release evidence.
