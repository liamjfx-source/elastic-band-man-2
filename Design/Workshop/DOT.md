# A working Woodland counter

The player can now collect reusable parts, process scrap, make tools and furniture, trade in pounds and complete orders for four customers. The original axe, log processing, equipment slot, enemy rewards and tutorial remain with their current owners. Prices, chances and hours below are candidate tuning.

## Add to the isolated candidate

1. Keep the expanded level and its actual Woodland nodes. Integrate #90 da977b8debe2331e1c04ea22229fd4a8b4dae52f and #111 da456a885a5d928a168ef0cce2845fdf1773dbbe including named_profile.patch. Use #112 c23b8a163f34a1e6f8333456d05ea5fedf117317 with menu.patch. Retain the source and both save pairs for the previous build.
2. Copy Source/ElasticBandManV2/Workshop. Reconcile Tools/Workshop/native.patch into EBMProfileStore.cpp after #111 and the actual EBMWorld.cpp. For a newer private gathering loop preserve the owner's existing timing, tool and tutorial hooks. Wrap only the gather interval in NextInterval using that owner's original interval as the last argument. Call Gathered once only after **successful** base insertion and regular XP, before decrementing the source and clearing Target. It cannot award the original item, consume a node, or replace the tutorial event. A rejected bonus keeps the original gather. Keep the two RefreshLight sites after creation and restoration.
3. When #102 916e4c1115219b8494a95d89da43a303cddfdf8d is staged, add Tools/Workshop/filter.patch to CalderwickCombat.cpp. The filter reduces chemical damage by roughly a third. Steam, valves, hazards, cadence and recovery stay with #102. Without that district a filter can be stored for later.
4. Build the private UE 5.9 candidate with -EBMStartMenu -EBMJourneys. Open Pause, Stories and local jobs. These pages register automatically. There is no new controller, interaction binding, placed asset or second HUD. #114 remains independent. Use the existing save menu to persist changes. For rollback return to the preserved build without this directory or these hunks. Keep newer Journey pairs intact, and never force a downgrade save after removing a feature.

## Play

- At existing scrap piles collect scrap as usual. Every two successful collections at level one also recover a part. The repeating sequence gives rubber, plastic, rubber, electronics, plastic and rubber. The magnet increases the rate to 85 parts per 100 collections. Searching stones recovers glass at 30 per 100 or 70 with the sieve. Both tools work from the bag and never wear out. Efficiency accumulates fractional yield by skill. Selling a tool removes its benefit when none remains.
- Use Workshop by the real bench. There are ten recipes in EBMWorkshopStock.cpp. Sort scrap into metal, wrap healing bundles, build a sieve, magnet, lantern or collar, make stools and rails or repair a clock or phone. Every recipe displays quantities in the bag and costs. Choose one batch or five when supplied. Crafting, Salvaging and Construction train only on completion, each with a separate efficiency remainder.
- Switch the field lantern on or off from Workshop. Only one transient shadowless light is attached to the player. It follows the current profile and survives a successful save and reload. Switch it off before selling your last lantern.
- Buy and sell uses the bound shop from 07:00 to 21:00. The current sky clock is authoritative. A map without that actor uses the project's noon start and 60-minute rule. An ambiguous clock disables the new counter. Ordinary starter loot securing still works at any time. The counter trades only the listed goods, excludes loose loot, hired or bought skis and axes, and accepts exact confirmed quantities. Costs and proceeds are checked again on confirmation.
- Paid orders offer £14 for a camp stool, £28 for two clinic rails, £24 for a mill clock and £27 for a shop phone. Hand in the actual goods at each destination. Each payment and fulfilment flag commits together, once per named adventure. No carry limit or remote fulfilment.

## Shared hooks

The workshop page stores the light switch, job receipts, material cycle and seven fractional remainders. Activity facts for other #111 listeners are Gather, Find, Craft, Buy, Sell and Delivery. The first five use exact bag keys and quantities. The last uses seat, steps, time or call. Read EBMLocalTime::Read(World) for a consistent minute and opening-range decision. Never count clock-reading or notebook browsing as a sale.

Astra ran no tests or Unreal. Dot owns the Windows integration, build, actual gameplay, saves, tuning acceptance and deployment. This source uses the original embedded item names and requires the corresponding named-profile extension. No private assets or existing save data are included.
