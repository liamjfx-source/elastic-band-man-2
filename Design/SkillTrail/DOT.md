# Connecting the backpack to the Adventure Book

V2-014C is a source handover for a separate copy of Dot's named-adventure candidate. Keep the accepted launcher and matching profile copies intact. No engine, asset, input, balance, save format, profile path or world change is needed. No tests or native execution by Astra.

**Revision 2** replaces the earlier #151 head db62fb35. TrailFriends already owns EBMTrail::FGuide. Use this complete revision of all four sources and the corresponding delta together. Mixing old and new edits would leave an ambiguous or missing type.

## Fit

1. Copy Source/ElasticBandManV2/SkillTrail into the connected source tree. Keep all four files. The source assumes the existing #90 backpack and #145 Journey, Workshop, Storybook, FieldBook and CombatKit. The module by itself does not change the older public prototype.
2. Reconcile exactly one six-file delta from Tools/SkillTrail, using the source tree with a normal Source/ElasticBandManV2 prefix. Use after_145.patch on the e73a3562116b29451de782217a69974252e81784 host without the #148 book join. Use after_148.patch after applying #148 at 742c1e2884ebab307dbea6aa3d5d31beda456726 including its book.patch. These two options use the same SkillTrail sources. No third overlay is needed for #149 or #150.
3. HOST.json lists both sides of each affected file in UTF-8 with LF. The backpack reference is #90 da977b8debe2331e1c04ea22229fd4a8b4dae52f with the actual #145 host delta. The other five inputs are from the #145 archive with the selected #148 derivative if applicable. For any later differences preserve the host and carry over the specific edits to MakeBackpack and its icons, EBMJoined::Open, FPanel, the Workshop yield helper and the Bench page. Observe the shared helper replacement in both the UI and the transaction. Keep the native gear, tutorial, tick, HUD, book registration, receipts and current gear balance.
4. The normal -EBMStartMenu -EBMJourneys options apply. No additional switch. Existing generic and tutorial fallback screens stay available. Older profiles retain the existing read-only and copy-on-save guards. To back out omit this folder and its one selected delta from the duplicate.

## Player flow

Open the backpack. The Skills page totals the six live levels out of 6,000. Selecting a skill shows the actual earning action and progress toward its next level. Combat uses damage dealt, with the current loop's regular hit ceiling and attack interval. Pickup estimates assume base actions. Bonus materials do not earn independent XP. Sorting and building point to their actual recipes. Workshop extra yields are the joined fractional award for that skill, independent of the starter axe and milling rules.

A stack can open its outstanding order, a relevant recipe or the shop price directly. Every new link goes through the existing Stories action to a registered page with a known topic. It cannot craft, spend money or turn in an order by itself. Tutorial drills keep their original scope. The original yes/no confirmation still rebuilds the offer from live inventory, session, station and opening hours. Home benches stay available on the #148 variant. Where the counter is closed the player can still read a price.

The workshop displays missing ingredients, exact output for one or five batches including carried bonuses, and XP limited to the amount remaining below level 1,000. Preview and mutation use the same integer carry. No XP for a bonus item. The loot comparison includes loose keepsakes. Newly acquired stacks become selectable on returning to the bag. Sold-out ones disappear, selection follows an existing name through re-sorting, and an empty final page rolls back to a valid one. Rebuild happens before making the new generation of buttons. Existing callbacks stay bound to their original generation.

## Native boundaries

Dot owns compilation, review, controller and touch fit, profile safety and deployment. In the separate build the important interactions are a sale of the final visible stack, a new crafted item sorting onto another page, a depleted five-batch ingredient, a level crossing with an extra output, read-only and stale confirmations, and returning to the original tutorial. No native success is implied by this source receipt.

