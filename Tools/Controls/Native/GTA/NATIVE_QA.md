# Native GTA profile QA — 25 December 2026, 02:40 GMT

Applied original archived patch cleanly to current isolated TrimHud candidate (which already contains native Hang, BandShot, atlas and trim updates). First Unreal 5.9 compile caught the checked conditional `FString::Printf` format in Meridian car prompt. Apply `native_printf_fix.patch` after the original exact-donor patch (the stored original manifest still describes the original patch). Rebuild: 4/4 actions, Result: Succeeded.

Native D3D12 1280×720 game test with `-EBMGTALayout -EBMGamepadSmoke`: exit 0, `EBM_GAMEPAD_SMOKE_PASS move=1 (157 cm) look=1 (24.5 deg) charge=1 launch=1 map_open=1 map_close=1`.

This used Unreal InputKey and actual game pawn/controller; synthetic input is not physical Xbox hardware testing. Trigger stretch/drive analog, Y boarding/exit, RB special, X enemy, LB grapple, D-pad, ski and rail contextual controls, old-profile/touch regression remain to be exercised independently. No live game overwritten. Existing controls remain opt-in and old launch unchanged. No physical device or full-route certification. LT lock-on, B crouch/dodge, R3 genuine look-back and controller expanded-atlas destination navigation still need gameplay implementation.
