# V2-013E — Native Woodland runtime binding candidate

This source bridges the accepted schema v2 environment to the existing native gameplay. It is not a generated or compiled map. Game Plan chapters 02, 03, 05, 06, 11 and 13. The original prototype and both independent preview maps remain unchanged.

## After native compilation

1. Compile the V2 project in the authorised UE Editor installation. Verify the engine version, Python plugins and native classes. Open the project and save or close dirty maps; stop PIE.
2. Execute `Content/Python/generate_woodland_playable.py` in the Editor. This uses the visual generator but chooses a separate `/Game/Generated/WoodlandPlayable/Play_<digest>` level, material packages and the new `EBMWoodlandGameMode`. It does not change the default project startup or cooking settings. No generated packages are committed.
3. Open the generated level and run PIE. Check the log for the 12 interaction nodes, exactly one PlayerStart and F111 hospital marker. The mode rejects missing, duplicate or mixed-fingerprint markers and pre-existing prototype gameplay nodes. Never merge preview actors into the old map.
4. Start at level 1 with no equipment. Collect a fallen log and all three separate scrap pickups, process two timber at the sawmill and craft one basic axe. Interact with stations from their approach marker. Check pickup depletion and respawn. Interactions use a provisional small coloured collision proxy, not finished art.
5. Fight the beginner enemy inside the 10 m encounter reservation, retreat beyond the boundary and verify it returns home without following onto the safe route. Kill and respawn it; verify target cancellation, damage XP, unsecured loot and securing at the shop. The leash is radial, not a navmesh or an animated return. Test at boundary, near props and bridge. The new mode deliberately does not spawn the level-50 prototype enemy.
6. Verify defeat/recovery at F111 using the player's actual capsule height and facing, fees and preservation of secured items/XP; validate blocked spawn behaviour. Confirm no old prototype hospital or hard-coded start is created. Check camera, water/channel edges, and actual physics; add out-of-bounds recovery before final release.
7. After this native acceptance, select the correct generated map for packaging and update cooking/startup config; preserve previews. Character art, automatic loose-band pickups, tutorial, saving, sound, equipment usage, balancing, full graphical quality and performance are still outstanding.

## Portable test

From project root (GCC/Clang):

    g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -I Source/ElasticBandManV2 Tests/woodland_runtime_math.cpp -o /tmp/woodland_runtime_test
    /tmp/woodland_runtime_test

The catalogue and radial boundary are engine-independent. This does not run native actor spawn, UHT, collision, generated assets, Python Editor calls or playtesting. The existing prototype map is intentionally still the default until the generated candidate passes native acceptance.
