# Native stretch reconciliation for the connected Zermatt candidate

Astra PR #100 exact head 2116e94fe5f831238af39f84df0045257336d2d5; parent source-only #99 checkpoint 547da9b6. Liam is actively playing the verified Zermatt candidate, so all work here is on an independent cloud source staging area. The playing executable, live game and saves are untouched.

## Integration

- Stage the new `StretchTargeting` source files, and apply `Tools/Stretch/Native/native_stretch_reconciliation.patch` only to an isolated copy of the exact expanded Windows donor. Verify normalized hashes in `ZermattReconcileManifest.json`. Do not overwrite expanded private world files with public ones.
- Explicit `-EBMUnifiedStretch` opt-in selects the new one-owner route; the prior `EBMAimedStretch` driver remains a fallback, and is never invoked from PlayerTick when this flag is enabled. The movement component is replaced by the Astra subclass, whose normal falling delegates to Unreal. No additional position snap or second launch.
- World tap is a click on release, early drag is the existing camera direction/gain, hold 180ms is aim and charge. V and RT use same driver. The existing compact elastic bubble (role 4) maps to the driver, not the map overlay (role 6). Right-stick look remains owned by the current controller, avoiding double-applied camera yaw. Modal/menu/map, rails/cabins/rides, skiing, cars, arcade, falls, focus loss, roof and combat guards cancel pending aim; menu Route remains once. The original HUD uses its existing compact three-button layout; no added bulky Ping panel. A real airborne launch witness is retained.
- `g++ -std=c++17 -Wall -Wextra -Werror Tests/Stretch/test_zermatt_ping_rules.cpp -o /tmp/ebm_ping_rules && /tmp/ebm_ping_rules` verifies portable tap/orbit/hold exclusivity, dedicated aim, cancellation, skill reach, exact math endpoint and rejection of blocked path. Exact zero-fuzz patch application to staged donor also passed. These are source and portable evidence only.

## Native release gates

**No native UE compile or deployment yet.** Once the player closes the running test, create a separate duplicate and disposable save; build UE5.9 and test actual left click/tap, camera drag, keyboard V, Xbox RT, touch elastic bubble, marker lock, roof landing at two Elasticity levels, blocker during flight, map/menu and ride cancellation, ordinary jump/grapple/ski/vehicle controls, and actual airborne tutorial credit. Verify camera direction and minimap unchanged. Keep the playing Zermatt shortcut and profile as rollback; stage separate test shortcut only after acceptance. Do not spend Astra usage on this QA.
