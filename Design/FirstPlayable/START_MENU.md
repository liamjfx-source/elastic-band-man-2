# V2-018D • Woodland main menu and local adventures

Liam's task 1 covers the start menu, six Classic Coil colours and local saving. This branch builds on the existing adventure rules and v3 save work in #25 and #26. The native owner is Dot. Keep the current Windows session, hero master, original level, launchers and personal saves intact.

## Storage contract

Each of three local adventures has its own pair of slots in user index 0, named `EBMV2_Adventure_1_A` through `EBMV2_Adventure_3_B`. Three is an initial menu choice. No erase or replace action is provided. Creation requires an unused number and a fresh, grounded hero at the tagged campsite with £0, full health and energy, six level-one skills at zero XP and an empty pack. The first verified write establishes the adventure. The following save creates the second copy. Later saves rotate into the older copy.

The menu reuses the v3 framed archive and existing validation. A distinct reflected UEBMProfileSave carries profile format 1, slot number, adventure GUID and UTC timestamp. The common payload also includes the donor's HeroPaletteIndex. Reject wrong types, incompatible formats, invalid colours, mismatched identities, unrecognised inventory and inconsistent copies. Compare the displayed revision with both files' selection before acting. Check the newly written file and all gameplay values before acknowledging a save. A damaged sibling allows recovery of the intact progress in read-only mode. No background autosave, cloud sync, concurrent writers, account service or anti-cheat is implied.

The first menu slot can read the original Woodland v1, v2 or v3 pairs if it has no files of its own. Keep the existing colour if present and otherwise use Classic. Continuing does not write. The first explicit save after continuing writes a separate menu copy. This branch never writes the old slots from the new menu. The legacy launcher continues to use its own pair. Do not switch launchers and expect two-way synchronisation.

Save at rest outside combat and active traversal. Load at the tagged campsite. A save includes XP, current bands, money, carried items, unsecured loot, bundles, energy, equipped axe, optional guide state, milestones and camera zoom. The first slice accepts Logs, Timber, Stone, Scrap metal, Basic axe and Healing bundle. Refuse unknown equipment on both save and load to avoid silent loss. Keep the expansion guard until the corresponding gameplay states have an agreed persistence contract. No exact position, ride, property or world-state snapshot.

## Integration boundaries

Use a fresh private copy of the existing expanded Woodland project with a bound tent and unique tagged player start. The map identity in the public integration history is `/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/TerrainTie/HostileReach/DT/AlpineSkiTradeRivercrestResortFreight`. Read the current private receipt before staging. Do not substitute an older map. Keep the Classic Coil material and colour preference hooks when reconciling the private donor. Never replace EBMWorld.cpp wholesale.

No game assets are distributed here. [Classic Coil source manifest and import](../../Tools/ClassicCoil/README.md) identifies the existing private dependencies. For rollback discard the isolated copy and use the earlier launcher. Public source base is `69d00d8878e302a15d7d8f437416693f14cd984c`. Dot owns build, input checks, save migration, failure injection, screenshots and approval evidence. No tests by the author.
