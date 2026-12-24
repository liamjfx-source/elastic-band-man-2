# Task 3 • Woodland backpack and training

Liam's instruction on 24 December 2026 is that the tutorial must teach the inventory, equipment, skill progress, recipe, healing and loot systems through play. This is a follow-up to the [Elastic action trial](ELASTIC_ACTION.md) at `24615a46bbc53cda7d4225092ac971065c4dadc1`. Use the same expanded Woodland level, Classic Coil materials, controls, journal and local adventures. Keep the current Windows trial and launcher safe.

## How practice works

The thirteen [Woodland actions](WOODLAND_TUTORIAL.md) retain their existing event checks. The backpack adds five independent exercises that can be done in any order. Browsing a tab, opening Pause or hiding the tutorial never completes an exercise. Finishing exercises does not grant cash, resources, equipment, XP, healing or a save. The player remains free to explore.

| Exercise | Evidence from the player | Connection to play |
| --- | --- | --- |
| Inspect a carried item | Select a stack whose live count is positive | Use a log to learn what the sawmill does. |
| Read an earned XP bar | Select a skill with earned XP and inspect its benefit | Gathering, salvaging, milling, crafting and actual damage change the relevant bars. |
| Track the axe recipe | Explicitly pin the basic axe plan | Gather missing resources, use the mill, then use the real bench. |
| Ready your band ping | Choose the built-in attack from Gear and enter combat mode | Select an actual enemy to attack. The existing hit lesson only counts damage. |
| Compare loot at risk | Compare outcomes while carrying loose loot or after a real shop transaction | See what the shop protects and what hospital recovery would cost. Selling requires the shop. |

Equipping and mending are separate world actions. The existing axe and bundle transactions remain authoritative. Players can complete them through normal controls. The gear page teaches both alongside the innate band attack. The starter catalogue has one tool, the basic axe, and no separate tradeable weapon.

## Save and asset contract

The 13 journal bits keep their original positions. The five exercise flags use bits 13–17 of the existing 24-bit tutorial field in order above. Preserve bits 18–23. Restore from the current adventure only. Saving must still pass the original pair, safety and readback checks. No save schema, item ID, economy, material or level change. Tracking a recipe is a temporary HUD choice. No expansion item may be silently lost or renamed.

All new interface marks are authored in Slate. The prior [versioned illustration and donor manifest](ELASTIC_ACTION.md) still applies. No new files from Fab or private assets. Native build, interaction and acceptance belong to Dot.
