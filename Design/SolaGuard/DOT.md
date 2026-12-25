# Sola Guard

V2-026L • Astra handover for Dot • source only

Teach Sola a trick by gathering stone where she points. A trained Sola can intercept part of a real melee hit when the player stays nearby. Three small sun fans spring from her hull towards the incoming strike and the existing notice shows the number of bands saved. The companion page explains training, readiness and recharge. The original stone clue, Trail Club reward and camp choices stay intact.

## Installation for the private candidate

Use a separate copy of the current working #155 Village or later local adventure. Keep the original Woodland map, native host, private campaign, old shortcuts and personal progress intact.

- Copy the two files in `Source/ElasticBandManV2/SolaGuard` and apply `Tools/SolaGuard/after_155.patch` once from the project root. Its four inputs are the #155 TrailFriends source and #145 AdventureHooks below. For a changed donor, keep the existing native calls. Only append the intercept after `Worn(H).Protect` in `EnemyContact` as shown, before returning true. Do not apply the native archive as a patch to an already integrated build.
- Build the normal UE 5.9 Development Editor target. No new module, imports, package directories, artwork, editor changes, saves or bindings. The three spare visual slots in the original Sola layout reuse `/Game/Generated/TrailFriends/P01/SM_SolaFan`. They are allocated with Sola and reused for each pulse. Other pets retain all leg and tail slots.
- Retain the working profile and journey switches and `-EBMTrailFriends`. Add `-EBMSolaGuard` for the opted-in standalone candidate. The existing #155 predicate checks on-foot availability. No need to enable free swing, online, city, seasonal or HomeRide services.

| Source archive | File below Source/ElasticBandManV2 | SHA-256 of LF donor |
|---|---|---|
| #145 `e73a3562116b29451de782217a69974252e81784` | AdventureJoin/EBMAdventureHooks.h | `a1040c2b51598d1c416afcacd2fc0fbe1a4e9e381e0d93e1335c75464f5bef20` |
| #155 `abcf0ffd353194d19a5dd02ffb82d18c2bd9744d` | TrailFriends/EBMTrailFriends.h | `7535f41aca87f1c8f383f06003644034f0007c5b2cf3c31e0663fbbcba08b250` |
| #155 | TrailFriends/EBMTrailFriends.cpp | `a2143b1409d9bbf9c423330dda507e9f8763ce8f7913affb1aa5ce7eb790b639` |
| #155 | TrailFriends/EBMTrailBook.cpp | `fd4fe383f29f29bd4a534d169252bfea7785ca98bff52535e0b89689e1d15dfa` |

## Rules and evidence for Dot

1. Finish the Ferry Light lamp or the two basic animal trails. Welcome Sola at the tent. Without a guided stone find she scouts normally. Confirm a find on the rock she currently points at. Only the existing committed `companions.seen & 4` unlocks the guard. A previously trained profile can use it immediately. No separate claim or payment.
2. Take an eligible enemy hit on foot within 4.4 m of her visible body with a clear path. The normal host repeats its range and sight check and waits for release. The guard runs after any dodge, interrupt and armour calculation. For an incoming amount of at least two, it saves one third rounded down, at least one and at most four. The host subtracts the remaining amount once, with a floor of one. At two incoming the player loses one band. At nine the player loses six.
3. Confirm a zero-damage dodge, a one-point hit and a blocked path preserve the pulse. A successful intercept uses the single charge for twelve world seconds across all enemies, including a second simultaneous hit. Check rest, recall and switching friends during recharge. The timer belongs to this guide and adventure session. A new hero session starts ready if trained. This timer is intentionally transient.
4. A missing or concealed drone, mount, airborne player, invalid profile, remote session, world hazard or attack outside melee leaves the base outcome intact. No new damage callback, XP, loot, attack delay, health write, feeding, permanent companion damage or daily obligation.
5. Watch the fans from behind the player and from the side. They are a short effect at the original point of impact. Check the standard recovery path on a fatal hit and compare with the switch absent. #174 and #177 are independent, with no shared source edits.

All native, balance and visual evidence remains with Dot. Astra executed no tests, build or gameplay. To roll back, remove the option or return to the untouched previous build. Git base `4b319db56c1ae712c9e8dddd6a9edead192c445a`.
