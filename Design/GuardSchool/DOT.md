# Guard school

An optional three-stamp lesson attached to the existing freight encounters. The warning and the part of the floor that can hurt the hero share the same transform. Stepping outside, jumping or interrupting the actual move gives a child several ways to handle the same fight.

| Existing role | Move and locked footprint | Full warning |
| --- | --- | --- |
| Guard or Sentinel | Alternating arm. Original 91 cm radius | 0.91 s |
| Pursuer or Containment Runner | Low piston thrust along the approach. 262 × 84 cm oval | 1.04 s |
| Research Warden or Containment Overseer | Twin mitts sweep across the player. 110 × 312 cm oval | 1.34 s |

A ring can change shape at the start of a new move. It never moves under the player's feet after that. A sloping, blocked or unsupported perimeter retains the original #145 circle and timing. Both ovals check actual feet above the locked floor plane. More than 48 cm clear avoids the strike. The original circle keeps its vertical check. With no movement and no interruption the original eligible contact, equipment and damage rules still apply.

## Integration order for Dot

1. Use a duplicate of the expanded named adventure with #145's actual Checkpoint, CombatKit, AdventureJoin and freight hooks. Keep #155's book integration and any newer menus. Keep existing enemies and marker names. The published references are Tools/HostileCity/build_city.py and build_underground_lab.py. **Do not rerun them.** No new map, actor, control, mesh import, clock, microphone, camera or launcher.
2. Add Source/ElasticBandManV2/GuardSchool's three files. Apply Tools/GuardSchool/after_145.patch once to Checkpoint/EBMCheckpoint.h and .cpp and VillageJoin/EBMShelves.h and .cpp. If the shelf has since grown, add just the guardcard term in Gear and discoveries, the include and availability check there. Preserve the accepted native fixes.
3. Apply Tools/GuardSchool/special.patch once to the active EBMWorld.cpp after its #145 attack integration. Only the two lines below the actual positive damage and both XP awards matter. #145's AdventureJoin/EBMAdventureHooks.h already includes Checkpoint/EBMCheckpoint.h. #158's earlier visual hook can coexist in either order. Keep the accepted special spend and critical roll, #113 Fire, positive HP subtraction, hit notice, XP, ordinary defeat and loot sequence intact.
4. Use `-EBMStartMenu -EBMJourneys -EBMCheckpointPatrol -EBMGuardSchool` with a separate writable slot in a world with the named markers. Open **Gear and discoveries → Guard school**. The shapes can also work without a profile. Stamps require the bound writable adventure. Complete combat and return to the tent for the prize.

## Evidence boundaries

* A stamp needs a confirmed live melee opportunity dodged at release, or a positive nonlethal special on that guard during a live wind-up. Escaping range, losing line of sight, opening the menu, reading the card, a queued attack, a miss and a stale session are insufficient. If the hero goes beyond 250 cm, the normal chase can cancel the mark. That is safe but earns no stamp. A closer dodge or a special can still count.
* Stagger cancels exactly the current mark, recoils, then allows a fresh wind-up after 920 ms. No writes to either combat timer, attack values, target, XP, energy, loot or player movement. No additional damage pass, collision body or invulnerability state. The Prototype Overseer and Calderwick keep their own attacks. No changes to #152.
* The guardcard v1 domain accepts only the three individual stamps and a collected flag that requires all three. Collection is a single #145 transaction at the registered Woodland tent giving two ordinary healing bundles once. Stamps and claim remain subject to normal save and reload. The amounts and warning times are initial tuning choices.
* Native work remains with Dot. Inspect a flat and obstructed mark, sidestep, jump, clean hit, pursuit, late and interrupted special, misses, HP and XP on defeat, hiding and respawn, slot change, all stamps and cold reload after one collection. Confirm old bosses and #158 flight remain independent. No tests, build, captures, import or release by Astra.

Remove the switch to recover the standard attacks while keeping the page reader. If removing the source, undo both patches in the disposable candidate, omit the module and use its pre-feature slots only. Keep saves with these stamps in their matching build.
