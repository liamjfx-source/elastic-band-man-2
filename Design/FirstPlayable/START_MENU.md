# V2-018D • Woodland main menu and local adventures

> On the backpack branch, use the [current staging instructions](BACKPACK.md#native-handover-to-dot). The earlier steps below describe the original feature. A named #84 duplicate needs only the twelve source files in the new receipt.

Liam's task 1 covers the start menu, six Classic Coil colours and local saving. This branch builds on the existing adventure rules and v3 save work in #25 and #26. The native owner is Dot. Keep the current Windows session, hero master, original level, launchers and personal saves intact.

This revision includes the [approved Elastic action title](ELASTIC_ACTION.md). For an existing #79 trial, follow its incremental upgrade path. The full donor procedure below applies to a clean duplicate.

## Start and pause

Use `-EBMStartMenu` only in the isolated native candidate with the installed `-EBMClassicCoil` hero. Launch the same Woodland map in standalone game mode. The switch is off by default. Leave out preview cash, rail showcase and screenshot switches. Those modes have different starting conditions and skip the menu. PIE, unattended automation, NullRHI, the original hero smoke run, multiplayer and other game modes bypass this entry point. There is no alternate map or launcher replacement. The public module alone does not supply the private Classic Coil rig or materials.

The controller waits for the original spawn to settle. It opens the menu at the bound camp and pauses the world. If camp binding or pausing fails, leave the existing game running without opening a profile. Continue uses the most recently saved readable slot. All adventures opens the list, including any empty or protected slots. New game offers the first free slot. A player can also choose a specific empty slot from the list. The six materials are `/Game/Characters/ClassicCoil/M_Classic`, `M_Candy`, `M_Ocean`, `M_Galaxy`, `M_Sunset` and `M_Forest`. They belong to material slot 0 on `/Game/Characters/ClassicCoil/SK_Coil`. If the rig or selected material is unavailable, keep progress untouched. Selection is provisional until Start adventure. With the starter bridge installed, players can toggle the existing guide on this page before creating the save, then change it from Pause. Cancelling creation keeps the live guide untouched.

Mouse and touch use the same Slate actions. Use arrows, Tab or the D-pad for focus, Enter or the south face button to select, Escape or the east button to return. Numbers 1–6 select a colour. The Pause button, Escape or controller Start pauses gameplay. Save progress is explicit. F6 opens Pause and saves to this adventure. F7 opens the confirmation for this adventure. Neither accesses the global pair while this menu is active. Reload at camp requires confirmation and the original tagged spawn. Main menu asks before re-opening this same level with its current travel options so one hero cannot inherit another's progress. Desktop Quit asks first. The safe confirmation default is Cancel. Writable adventures offer Save and return to menu or Save and quit. A failed write or readback returns to Pause without leaving. Read-only adventures offer only Cancel or an explicit exit without saving. The question screen shows the last save, not the current unsaved balance.

The layer owns its pause, removes itself on controller teardown and ignores stale widget actions. The menu never consumes gameplay input without the switch. The only public controller hook is the early call to `UEBMStartMenu::Route` in PlayerTick. Keep the private donor's existing controller and merge the optional hooks described below. Do not substitute the public controller for the donor.

## Storage contract

Each of three local adventures has its own pair of slots in user index 0, named `EBMV2_Adventure_1_A` through `EBMV2_Adventure_3_B`. Three is an initial menu choice. No erase or replace action is provided. Creation requires an unused number and a fresh, grounded hero at the tagged campsite with £0, full health and energy, six level-one skills at zero XP and an empty pack. The first verified write establishes the adventure. The following save creates the second copy. Later saves rotate into the older copy.

The menu reuses the v3 framed archive and existing validation. A distinct reflected UEBMProfileSave carries profile format 1, slot number, adventure GUID and UTC timestamp. The common payload also includes the donor's HeroPaletteIndex. Reject wrong types, incompatible formats, invalid colours, mismatched identities, unrecognised inventory and inconsistent copies. Compare the state, sequence and payload CRC of both copies before acting, including the older backup. After a write, check that the retained side is unchanged. These guards detect stale selections and accidental corruption. They do not lock out another game process. Check the newly written file and all gameplay values before acknowledging a save. A damaged sibling allows recovery of the intact progress in read-only mode. No background autosave, cloud sync, concurrent writers, account service or anti-cheat is implied.

The first menu slot can read the original Woodland v1, v2 or v3 pairs if it has no files of its own. Keep the existing colour if present and otherwise use Classic. Continuing does not write. The first explicit save after continuing writes a separate menu copy. This branch never writes the old slots from the new menu. The legacy launcher continues to use its own pair. Do not switch launchers and expect two-way synchronisation.

Save at rest outside combat and active traversal. Load at the tagged campsite. A save includes XP, current bands, money, carried items, unsecured loot, bundles, energy, equipped axe, optional guide state, milestones and camera zoom. The first slice accepts Logs, Timber, Stone, Scrap metal, Basic axe and Healing bundle. Refuse unknown equipment on both save and load to avoid silent loss. Keep the expansion guard until the corresponding gameplay states have an agreed persistence contract. No exact position, ride, property or world-state snapshot.

## Native handover to Dot

The [overlay tool](../../Tools/NativeQA/StartMenu/stage_start_menu.py) and [controller hook](../../Tools/NativeQA/StartMenu/EBMStartMenuBridge.inl) target the private Classic Coil donor with the #25 journal and either #25 or #26 save baseline. The tool recognises the five earlier private palette edits. It preserves the legacy launcher's own save and colour path and isolates the new path. The separate F5 guide and F9 equipment bindings stay in the donor. The bridge reads their actual state. A verified write updates the journal. A restore sets its milestones, equipped axe, guide, zoom target and hero colour.

1. Use a **disposable private duplicate** of the current expanded game containing the original controller, Classic Coil driver and installed materials. Keep the latest mouth work and camera fixes. No live build, running session, shared folder of personal saves or public asset upload. Use a clean local save directory in the duplicate. Keep copies of older progress only in a separate migration fixture.
2. From the PR checkout use Python 3.10 or later to prepare an overlay outside both trees. The example paths below are placeholders. Only the output is written. No engine, launcher, map or profile is opened. Source files in the output include private donor code and stay private.
3. Inspect `StartMenuSourceReceipt.json` in the output. It lists the SHA-256 values of the inputs and staged files. Copy the staged source files and the one public `Content/EBMMenu/ElasticAction.png` in the receipt into that unchanged duplicate, preserving relative paths. If a guard fails, retain the donor. Report the differing filename, anchor or blob ID for reconciliation. Never resolve this by copying the public world over the private one.
4. Build the Win64 Editor target with the installed UE 5.9. Use the duplicate's current map receipt and a standalone game process. The following example assumes PowerShell, an idle native host and an isolated copy. Keep its process separate from the showcase.

```powershell
$project = 'D:\Private\WoodlandMenuCandidate'
$overlay = 'D:\Private\MenuOverlay'
$engine = Join-Path $HOME 'Epic Games\UE_5.9\Engine'
$uproject = Join-Path $project 'ElasticBandManV2.uproject'
py -3 Tools\NativeQA\StartMenu\stage_start_menu.py --project $project --output $overlay
if ($LASTEXITCODE -ne 0) { throw 'Reconcile the named source before continuing' }
# Review the receipt and copy the staged Source files and Content/EBMMenu/ElasticAction.png into this duplicate.
# Once staged, use the following commands in the private build shell.
& "$engine\Build\BatchFiles\Build.bat" ElasticBandManV2Editor Win64 Development "-Project=$uproject" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw 'Keep the compiler log and stop this candidate' }
$map = (Get-Content "$project\Saved\HeroVerifiedReceipt.json" -Raw | ConvertFrom-Json).map
if ($map -notmatch '^/Game/Maps/[A-Za-z0-9_/]+$') { throw 'Read the current expanded map receipt first' }
& "$engine\Binaries\Win64\UnrealEditor.exe" $uproject $map -game -windowed -ResX=1280 -ResY=720 -d3d12 -sm6 -NoP4 -NoLiveCoding -NoSplash -EBMRoofPilot -EBMBuildingInteractions -EBMAimedStretch -EBMStreetCar -EBMAdventure -EBMClassicCoil -EBMStartMenu
```

Use the current receipt's location when it differs. The last public register entry for the expanded map gave SHA-256 `30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f`. This is historical identification only. Never roll a newer candidate back to match it. No map edits are required.

### Native acceptance still outstanding

| Dot's pass | Evidence to record against the exact PR head |
| --- | --- |
| Build and start | Editor build log, native launch line, current game mode, map identity, bound tent, original hero and mouth. No second colour picker or preview money. |
| Play and continue | Empty-slot start, named palette and material, £0, six level-one skills. Gather, process, craft, equip, fight, heal and secure loot. Save twice, exit, cold launch, continue at camp. Compare pack, loot risk, money, XP, colour, camera and journal. |
| Input | Keyboard, pointer, controller, touch, resize, cancel defaults, pause ownership, resume camera, no click-through. Preserve atlas, arcade, ride, traversal and equipment inputs. |
| Storage | Isolated fixtures for original v1, v2 and v3, all three independent slots, full list, protected newer formats, stale choices including backup-only changes, damaged sibling, unwritable disk and missing material. Compare earlier files before and after. |
| Exit and rollback | Reject unsafe load away from camp, cancel or accept return to the same level. Check that a failed Save and quit leaves the session open. Confirm the old launch path and project still work. Record outstanding regressions and genuine player-view evidence. |

## Integration boundaries

Use a fresh private copy of the existing expanded Woodland project with a bound tent and unique tagged player start. The map identity in the public integration history is `/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/TerrainTie/HostileReach/DT/AlpineSkiTradeRivercrestResortFreight`. Read the current private receipt before staging. Do not substitute an older map. Keep the Classic Coil material and colour preference hooks when reconciling the private donor. Never replace EBMWorld.cpp wholesale.

The sole new runtime asset for the menu is the public [Elastic action PNG](ELASTIC_ACTION.md). [Classic Coil source manifest and import](../../Tools/ClassicCoil/README.md) identifies the existing private dependencies. For rollback discard the isolated copy and use the earlier launcher. Public source base is `69d00d8878e302a15d7d8f437416693f14cd984c`. Dot owns build, input checks, save migration, failure injection, screenshots and approval evidence. No tests by the author.
