# Bobbin in the Woodland clearing

Dot's #176 receipt still shows a block for the actual Failed Experiment. This layer turns that opponent into a little over-wound spool sorter. Watch the gauge load, the leaf rotor speed up and the mitten draw back. Move clear of the ring or jump as the spring unfolds. The winding key is on the back. The original level, name and hit volume remain unchanged.

## One source choice for the current host

1. Work in a copy of the current #176 adventure, retaining its actual #145 Checkpoint module, normal node binding, #156 tool gestures and #158 corrected flight import. Add the two files under Source/ElasticBandManV2/SpoolBuddy. No assembly changes to the hero, guard mesh batcher, movement controller, XP, backpack, volume or map.
2. Apply **one** patch. Use Tools/SpoolBuddy/after_145.patch for the current #145 Checkpoint, or after_174.patch if Guard school has already been added. The latter includes its recoil adjustment and keeps its existing special and shelf edits. If adding both to a fresh copy, add Guard school first. HOST.json identifies the public text references. Do not replace either native file with a public snapshot.
3. In the actual EBMWoodlandGameMode.cpp, the only two edits are the Checkpoint header and `UEBMCheckpoint::Install(*N,N->Label);` immediately **after** the enemy's existing N->SetHome. Keep the original EBM_BOUND assignment before the call. Preserve any later binding validation and all marker positions. Do not add the call to every node tick, a courier, a boss, an unrelated character, a fixture, or AEBMNode::Configure.
4. Use the unchanged #104 forms.py and materials_editor.py in a sibling Tools/Meridian directory. In a new private candidate with Geometry Script and Python outside PIE, run Tools/SpoolBuddy/import_editor.py. The recipe creates ten original static meshes and one material in the fresh /Game/Generated/SpoolBuddy/B01 directory. Include them in the candidate cook. It refuses an existing library. It does not read any character or map asset.
5. Use `-EBMSpoolBuddy` on that copy. The ordinary #145 EnemyContact call in the active joined game is required. The independent -EBMCheckpointPatrol switch is optional. Bobbin receives the normal 0.91 s Patrol warning, with one locked 91 cm radius circle and the existing dodge ruling. With #174, -EBMGuardSchool and -EBMCheckpointPatrol together, the same real encounter also qualifies for a first Patrol stamp.

## Ownership

* Attach only at the real level-one enemy with EBM_BOUND=encounter.spawn, exact label Failed Experiment - Lv 1, home, visible default cube, 100 × 100 × 180 cm size and the existing query response. A changed marker, custom enemy visual or missing part leaves the original in place. There is never a second target. Only the cube's drawing is hidden. The existing shape still accepts the original clicks and band shots.
* Fifteen visual joints use ten shapes. World-space heel contacts alternate, with a planted foot and one advancing foot. Traces ignore the combatants and use static supports. Missing support uses the ordinary foot plane relative to the actor. Turns, locked aim, pull, release, flinch and recoil come from #145's display. The pressure needle and iris are articulated. Walking is observed from the original swept chase. The spring never applies an impulse. No physics or collision is added to any visual piece.
* Incoming damage remains in the existing eligible contact path, including sight, home, range, the #145 warning, protection, native cooldown and recovery. No extra hits. HP loss and native depletion drive reactions, hiding and reset. The existing 15-second respawn and loose drops are retained. A failed visual fit cannot create prizes or block the hero.

## Dot's checks and rollback

Use the actual level-one encounter on a separate slot. Inspect the body and gait on Woodland grades, clicking at the torso, contact with #158's loop, marked and dodged melee, escaping the leash, defeat, XP, loot, original respawn, pickup and recovery, and ordinary freight encounters. Confirm motion at low and normal frame rates and the missing-kit fallback before promotion. Original #176 evidence only covers the earlier block. No native claims, tests, compilation, import or screenshots by Astra.

Omit -EBMSpoolBuddy to leave the original enemy alone. To remove the source revert the chosen patch and omit the two additions and B01. No save fields or data conversion.
