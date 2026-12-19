# V2-018A: local Woodland persistence candidate

Native Unreal USaveGame source, standalone Woodland only. F5 saves at rest outside combat, F9 loads at rest within 3 m of the tent PlayerStart. No saved world positions, online account, automatic cloud sync, autosave or rollback protection. Restarting the game starts at the tent; explicitly load there. Secured inventory and unsecured money/bundles remain distinct; no death bypass is claimed. These are provisional single-player rules pending playtest.

Two rotating slots preserve the newest previously valid snapshot while writing the other. Validate schema, six cumulative XP values, health against capacity, nonnegative balances and finite energy, positive inventory counts. Read back and compare after saving. Unknown loaded schemas are preserved; if both copies exist but neither is valid, refuse replacement. OS-level durability, binary corruption, interruption and engine serialization require actual native verification. Local saves are not authoritative multiplayer records.

Portable test:
    g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -I Source/ElasticBandManV2 Tests/save_native_math.cpp -o /tmp/ebm_save_test
    /tmp/ebm_save_test

Native acceptance: compile/UHT; generated Woodland mode; gather/craft, fight, secure loot, save twice, close and reopen, F9 at tent; verify XP, inventory, health, energy and unsecured balances. Test failed write and corrupt newest slot (using disposable test data), unknown schema, missing save, combat restriction, no save outside Woodland, and fallback to earlier copy. Never corrupt a player's real save. Touch controls, main menu and optional autosave remain future integration.
