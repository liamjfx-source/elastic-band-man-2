# V2-018B local progress

This candidate covers the save service in chapters 04, 05, 06, 10 and 11. V2-019B owns the controls, menu and application of equipment, tutorial and camera state. There are no automatic saves, changed maps or new binary assets. Source origins and private runtime requirements are in [the dependency receipt](manifest.json).

## Integration

Include `EBMSaveGame.h` from the controller implementation. On the game thread, capture actual equipment and tutorial state plus preferred zoom in centimetres. A collision-shortened camera distance is temporary and must stay out of the save. Use the return value to decide whether to advance the tutorial, close a menu or update local UI. The service sends a player notice on success or refusal.

```cpp
EBMLocalSave::FPreferences State{bAxeEquipped, TutorialMilestones, bTutorialEnabled, PreferredZoom};
const bool bSaved = EBMLocalSave::Save(Player, State);
```

```cpp
EBMLocalSave::FPreferences Restored;
if (EBMLocalSave::Load(Player, Restored))
{
    bAxeEquipped = Restored.bAxeEquipped;
    TutorialMilestones = Restored.TutorialMilestones;
    bTutorialEnabled = Restored.bTutorialEnabled;
    PreferredZoom = Restored.CameraZoom;
}
```

- Query `EBMLocalSave::HasSave()` once on opening a menu. This reads and validates the slots synchronously. A successful query does not bypass the checks when loading.
- Allow explicit save at rest. Load at rest within 300 cm of the marked campsite start. Both need standalone authority, one local controller, the Woodland game mode, a bound tent, a unique tagged start, a living grounded player, speed below 10 cm/s, and no interaction target, aggro, queued special, charge or grapple. The caller must also exclude any new traversal, vehicle or activity states. Use one process per save directory.
- Loading restores six skills, health, energy, cash, inventory, unsecured cash and unsecured bundles separately. It clears transient action state and leaves the world and pawn position intact. Map edits, pickups, respawn timers, enemies and other world state are outside this snapshot.
- The current item IDs are `Logs`, `Timber`, `Stone`, `Scrap metal`, `Basic axe` and `Healing bundle`. Counts must be positive signed 32-bit integers. New item types need explicit schema support before they can be saved. An equipped axe requires ownership. Zoom spans 220–1800 cm and the lower 24 tutorial bits are available. These local settings remain provisional.

## Recovery and compatibility

The new pair uses platform save slots `EBMV2_Woodland_Local_v2_A` and `EBMV2_Woodland_Local_v2_B`, user index 0. A 16-byte little-endian header stores the magic `EBMS`, version, payload byte count and CRC32. The payload is a UE save archive. The checksum detects accidental damage. Local files are trusted input and cannot establish ownership, prevent intentional modification or serve as multiplayer authority.

The original PR #10 pair stays read-only. If **both** v2 files are absent, the service checks `EBMV2_Woodland_Local_A` and `EBMV2_Woodland_Local_B`. Load first to keep prior progress. A legacy load defaults to an unequipped axe, tutorial on, no milestones and 480 cm zoom. The next explicit save writes v2. Once either v2 slot exists, legacy files are never silently substituted. Back up both pairs privately before changing game builds.

| State | Load | Save |
| --- | --- | --- |
| No files | Unavailable | Write A |
| Healthy pair or single copy | Highest positive sequence | Write the other slot and reload it for a full field comparison |
| Equal sequences, identical data | A | B |
| Conflicting sequences at the same generation, unknown schema, unknown items | Refused | Refused |
| Damaged or unreadable copy | Restore a valid sibling with a warning if one exists | Refused |
| Highest sequence exhausted | Latest valid copy | Refused |

If a write or verification fails, keep the game open until a recovery plan is in place. A failed write may have damaged the target slot. The service never targets the latest valid copy. It cannot guarantee OS-level durability or distinguish a platform reporting an inaccessible file as absent. Do not edit files while playing. To recover, close the test instance safely, preserve a verified private backup of all files, then move only the confirmed damaged file out of the active directory in a disposable copy. Reopen, load the surviving progress, check the balances and equipment, then explicitly save. For conflicting or incompatible files, use the matching build and recover the desired version before changing files. Never delete the only copy.

## Tests and rollback

From the repository root with assertions enabled, run the portable tests in a writable build directory.

```sh
mkdir -p Saved/PortableSaveQA
g++ -std=c++17 -Wall -Wextra -Werror -Wpedantic -fsanitize=undefined -fno-sanitize-recover=all -I Source/ElasticBandManV2 Tests/save_native_math.cpp -o Saved/PortableSaveQA/save
Saved/PortableSaveQA/save
g++ -std=c++20 -O2 -ffast-math -Wall -Wextra -Werror -I Source/ElasticBandManV2 Tests/save_native_math.cpp -o Saved/PortableSaveQA/save-fast
Saved/PortableSaveQA/save-fast
```

The optimized run guards against discarded non-finite checks on energy and camera data. These tests cover range checks, item IDs, level boundaries, slot decisions, truncation, header validation and changed bits. The portable checksum stand-in checks buffer routing only. The UE automation test exercises the actual engine checksum and in-memory serialization, including an unframed archive made with current class defaults. A real PR #10 file remains a separate migration test.

1. Use an isolated private checkout with UE 5.9 and the Windows C++ toolchain. Run `Build-Unreal.ps1` in its default Editor-only mode with `-EngineRoot` pointing to the installed engine. Do not run map generation or replace working content.
2. With the Windows host available exclusively, run `EBM.V2.Persistence.InMemory` from the Editor Automation panel. It does not write to disk. Also run the existing progression, inventory, combat and recovery tests.
3. In a separate integrated build with V2-019B, use the verified existing persistent level and a disposable project save directory. Confirm the tagged start and bound tent before testing. Earn XP, craft and equip the axe, defeat an enemy, secure rewards, heal and set preferences. Save twice with distinguishable balances, restart, then load at camp. Verify every field, including the separation of newly earned at-risk loot. Confirm no undesired teleport, pending attack or retained action.
4. On disposable copies only, test a real v1 archive, absent slots, denied writes, corrupt latest slot, incompatible schema, conflicting sequence, combat, movement, out-of-camp load and a failed map binding. A failed load must leave both gameplay state and caller preferences unchanged. Compare retained backups and original v1 files byte-for-byte. Keep logs private.
5. Roll back by selecting the preceding verified build and its matching backed-up slot pair. Older builds cannot read v2 progress. Keep the new pair intact for a later return. This lane does not alter launchers, configuration, private content or existing maps.

UE compilation, UHT, actual disk I/O, migration from a historical native file, integrated gameplay and Windows packaging require native evidence. Portable validation alone cannot establish those results.
