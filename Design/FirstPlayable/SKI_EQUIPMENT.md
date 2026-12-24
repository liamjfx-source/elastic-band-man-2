# Ski equipment — persistence first

Owner asked that hired skis travel from High Ridge to Zermatt, be hireable there, and that bought skis remain in each player's inventory. Issue #89. This branch is stacked on #83 and does not touch native travel, map placement or the running adventure.

## Existing item keys and prices

- `Rental ski kit`: skis, boots, poles, one outstanding hire. Existing price £4 plus refundable £12 deposit.
- `Owned ski kit`: one purchased kit at the existing £30 price. Never eligible for a rental refund.

No kit is a valid state; exactly one of the two kits is valid. The game must not accept both simultaneously or negative/duplicate counts from a corrupt archive. The two keys are now recognised in save validation. The existing UE inventory map already serializes them without adding a schema field. Old saves with neither item remain valid. Older builds will protect an unrecognised save rather than silently discard the item. The backpack displays the actual carried item and Gear explanation.

`EBMSkiEquipment.h` is a pure transaction decision helper for the two region adapters. It does not award gear or alter a wallet by itself. The current High Ridge shop already uses the same keys and prices. Conditional approval, actual shop proximity, and atomic inventory/money commits are required before applying the result. No prices or reward changes.

## Not implemented by this source patch

R48 still loads a separate level using a distinct preview purse; its current showcase keeps a snapshot of Woodland inventory for the return only. The new adventure does not yet travel through R48. To complete #89, integrate the named profile and authoritative inventory/wallet across both levels without losing the current adventure. Carry/render the kit on actual walking rig; stow during chair, train and gondola boarding; reattach after landing, with no new charge. Add the surveyed Zermatt shop once #85 placement is approved. Save purchased and hired kits in the active named profile; return legitimately rented kits exactly once. Animation is assigned to Astra #88. Do not deploy the source patch independently of its full #83 dependency.

## Regression checks

Compile `Tests/FirstPlayable/test_ski_equipment.cpp` with a C++17 compiler and include `Source/ElasticBandManV2`. It exercises exact item keys, invalid and duplicate quantities, insufficient funds, ownership, deposit overflow, cross-region value preservation, and repeated hire/return. Native save/load, backpack layout and both region transactions still require isolated testing. Preserve personal save slots and the live launcher; do not publish private assets or saves.
