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

## Open the backpack

Use **Backpack** beside Pause during play or choose **Pause → Backpack**. **Pause → Starter guide → Backpack practice** jumps to the chosen exercise. **Lessons and skills → Inspect skill rewards** opens the six skill bars. The tracker offers an exercise when its required items or XP exist. Healing and active combat take priority. A manually pinned recipe can remain visible with tutorial hints hidden. The pin clears after the result count increases or on loading a profile.

Select a tab with the pointer, a tap, 1–5 or the controller shoulders. Move between controls with arrows or the D-pad. Enter or A selects the focused action. Esc or B goes back to the page that opened the backpack. **Resume** returns directly to play. **Go to Pause** reaches the save controls from a backpack opened in play. Equipping, using a bundle and readying a ping return the player to the game. Previewing a recipe or hospital visit never spends anything.

The pack shows six stacks per page. It imposes no inventory capacity or weight limit. Items outside the six supported save IDs keep their original names. An unsupported stack must block a save, never silently disappear. The skill page shows the existing progression ratings. The starter recipe costs are fixed and there is no playable construction job in this scope.

## Native handover to Dot

Use a **new private duplicate** of [the named trial #84](https://github.com/liamjfx-source/elastic-band-man-2/pull/84) at `336aec3d591e03afa7a3ea2579be3c4f809a0f89`, including its local left-drag fix and the UE 5.9 corrections from [#82](https://github.com/liamjfx-source/elastic-band-man-2/pull/82). Leave Liam's running game, shortcuts, personal profiles, current expanded level and original assets alone. Use separate disposable saves and an idle native build slot. Do not publish the private project or any save files.

From the pinned #83 checkout, use Python 3.10+ and a new output path outside both the project and checkout. Example paths are placeholders.

```powershell
$project = 'D:\Private\WoodlandPackCandidate'
$overlay = 'D:\Private\WoodlandPackOverlay'
py -3 Tools\NativeQA\StartMenu\stage_start_menu.py --from-84 --project $project --output $overlay
if ($LASTEXITCODE -ne 0) { throw 'Preserve the donor and reconcile the reported file' }
```

The [staging script](../../Tools/NativeQA/StartMenu/stage_start_menu.py) reads the duplicate and creates a directory of proposed changes. Check `StartMenuSourceReceipt.json` for `mode = update-84`, the exact `menu_base` above, `source_only = true`, the already-installed approved title SHA-256 and an empty `content_sha256`. Compare the input SHA-256 values against the **unchanged** duplicate before copying. Apply only the twelve files in `overlay_sha256` under `Source/ElasticBandManV2` to that duplicate, then compare the copied hashes. No flag is a fallback for a failed check.

| Files on the #84 path | Expected action |
| --- | --- |
| EBMStartMenu.h, EBMStartMenu.cpp, EBMStartMenuGuide.cpp, EBMStartMenuView.cpp | Update menu pages, controls and tutorial attachment while retaining name entry and the existing player tag. |
| EBMWoodlandGuide.h, EBMWoodlandGuide.cpp, EBMWoodlandGuideView.cpp | Update the journal view, hints and recipe tracker. |
| EBMBackpack.h, EBMBackpack.cpp, EBMBackpackRules.h, EBMBackpackView.cpp, EBMStartMenuPack.cpp | Add five files. An existing file with one of these names requires reconciliation. |

The #84 path leaves EBMProfileStore, EBMStartMenuTitle, the bridge, build rules, controller, camera, input config, title illustration and all other assets in place. Keep any newer work if source IDs differ. Share only conflicting filenames and blob IDs for reconciliation. Roll back by discarding the disposable candidate or restoring its original source snapshot and removing only the five new files in this table.

Older duplicates have separate paths. `--from-82` requires the compiled menu at `036f341575b8adf0294ec0da7fcd6037c91e3a2f` and also supplies named profiles and the matching title source. `--from-019c` requires the [#79](WOODLAND_TUTORIAL.md) trial at `8b76b2792fc2e9654796d297a8adae7dfb143a75` and also installs the title PNG, build rule and corrected bridge. The no-flag path is reserved for a clean [#25 or #26 donor](START_MENU.md#native-handover-to-dot). None of these routes runs the separate #84 mouse patch. Retain its private changes where present. Older donors require separate input reconciliation before comparison with #84.

### Evidence requested

Use the [Win64 Development Editor build and launch commands](START_MENU.md#native-handover-to-dot) **after** the overlay above. Skip the clean-donor staging command there. Use the current private map receipt and DX12 SM6 with `-EBMAdventure -EBMClassicCoil -EBMStartMenu` and the existing movement flags. Keep showcase, preview money and teleport flags off. The [earlier map and artwork receipts](ELASTIC_ACTION.md) are historical references. Never replace a later verified map.

1. Record the exact GitHub head, private overlay receipt, map identity, UE version, compiler result and launch mode. Confirm the C title, named and legacy slots, colour, overhead tag, ordinary left drag and prior controls. Keep personal data out of shared captures.
2. Use an empty disposable adventure. Open every tab, return to the right menu and resume. Check pointer, keyboard, controller, touch, wide and narrow screens, and that HUD buttons do not send clicks into the world. Repeated clicks, opening tabs, empty stacks, zero XP and a full-health heal must give no practice credit or free resources.
3. Gather a log, inspect it and select the earned Gathering bar. Track the axe. Gather three scraps, mill one log into two timber, make one axe and equip it. Check live counts, projected pickup intervals, actual XP and automatic pin removal. Toggle the guide off and on, including a manual pin. Save one profile and switch to another to check isolation.
4. Ready a ping without firing. Select the enemy and land a real hit. Win loot and compare shop and hospital outcomes before spending. Check healing while injured, loose-first bundle use, the shop transaction, equipment retention and the existing 13 journal events independently of the five new exercises.
5. Save and cold-load at camp. Check player name, colour, XP, five exercise flags, equipment and loose versus secured totals. Verify failed or protected saves retain pending exercise state and old copies. Cover an unsupported stack, a seven-stack page, a level transition, a max-level bar and stale input on an isolated fixture. Confirm a legacy adventure starts with no fabricated practice credit.
6. Return player-view captures of the backpack, pinned recipe, actual action and restored progress. Record any clipping, performance regression, access problem or discrepancy against the exact candidate. Earlier #82 and #84 receipts cover those builds only. The new work remains pending independent native review.
