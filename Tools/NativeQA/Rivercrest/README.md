# Rivercrest Arcade (V2, UE 5.9)
Original source and generated geometry, free play, no prizes or purchases.
No third-party asset import required. Candidate currently renders world UI with
native Canvas, not a browser. Minigame session highscores reset on relaunch.
Do not commit Saved generated logs or map binaries directly to the public repo.

1. From this directory, run python apply_arcade.py "<candidate>" to validate
   guarded source anchors. Run it again with --apply on the dedicated candidate
   copy only, before UE compile. It adds three module files and deposits the map
   generator in Saved. It does not edit the active shortcut.
2. Build Development Editor Win64 and only then run UnrealEditor-Cmd with
   -run=pythonscript -script="<candidate>\Saved\BuildRivercrestArcade.py"
   -unattended -nullrhi -NoP4 -NoLiveCoding, project as first path argument.
   Only one Unreal process. The generator clones the map specified in
   Saved/RivercrestResortReceipt.json (or EBM_ARCADE_BASE_RECEIPT). Default
   child map AlpineSkiTradeRivercrestResortArcadeA; set EBM_ARCADE_DST to a fresh
   sibling including RivercrestResortArcade if retrying. No source map overwritten.
3. Confirm RIVERCREST_ARCADE_NATIVE_GENERATION_PASS, actual map and receipt
   Saved/RivercrestArcadeReceipt.json. Read arcade.entrance (XYZ pitch yaw roll)
   for the dedicated Unreal game/windowed shortcut. Keep -EBMBuildingInteractions
   and other flags from the previous test shortcut. No packaging/promotion before testing.
4. Walk in from Meadow/Midway side at normal speed. Stand at three distinct
   marked cabinet fronts. Test E, X and direct cabinet/prompt click. Stoplight:
   hit Stop/Space/A in the gold stripe, five rounds. Signal Sequence: watch
   the lit numbered/word-labelled panels; repeat on 1-4, printed D-pad directions,
   click or touch. Band Blaster: 18 seconds of live bright targets and point
   feedback. Verify wrong-input penalty, positive scores, result & replay, then
   click Exit or Esc/B; walk out without a camera or input lock. Try the park's
   existing coaster/slide route and atlas to catch regressions.
5. Six air-hockey tables, prize display, bench/café and scenic decorative
   cockpit forms are props. Do not represent them as extra minigames.

Portable C++ rules: build test_arcade_rules.cpp with strict C++17 and run it.
Native verification must cover real assets, collision, correctly registered
route, key input, HUD readout and return to world. Restoring the previous launcher
target is the rollback; the earlier map remains unchanged.
