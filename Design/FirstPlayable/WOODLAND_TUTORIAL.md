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

## Ground rules

Use the current native controller and the #25 journal's earned bits. The route is advice. The player can leave, do activities out of order and resume. When a recipe has already consumed its materials, the completed lessons stay earned. If the player needs more materials or loses unsecured loot, the guide points back to the relevant resource or encounter. It never attacks, teleports, grants items, changes XP or consumes a healing bundle automatically. Saving and loading always use the player's existing adventure.

The tracker uses the runtime `EBM_BOUND` identifiers from `EBMWoodlandRules.h`. It excludes decorative objects and duplicate bindings. Depleted resources give way to the next available source. Where all are depleted, use their actual respawn timers. The final return target is the unique tagged `player.start`, which is the point the save loader checks within 300 cm. No navigation mesh, satellite map, historic layout or fixed coordinates are needed. Directions are bearings, not guaranteed paths.

## Source and native dependencies

* `Source/ElasticBandManV2/EBMWoodlandGuideRules.h` selects the next useful activity from the journal, current health, inventory, combat and save readiness.
* `Source/ElasticBandManV2/EBMWoodlandGuide.h` and `.cpp` resolve the real actors, action hints, resource timers, quantities and feedback.
* Retain the current native Classic Coil character and the [private asset receipt and build instructions](START_MENU.md). No new art, content packages, licensed files, travel shortcuts or world generation. Use the current private expanded map receipt. Preserve the latest mouth correction from main `da4d6cbe88155446c84bf5cdd9e30a8a4be8d278`.
* This is a source candidate stacked on #78 at `dfddf61efa74e180594c3f7bdece73ac1b24e6dd`. Discard the private duplicate to roll back. Do not change the live launcher or personal saves.

## Evidence status

No author tests, staging run, native build, captures or gameplay acceptance. Keep native verification and merge approval with Dot. A source checkpoint by itself is not release evidence.
