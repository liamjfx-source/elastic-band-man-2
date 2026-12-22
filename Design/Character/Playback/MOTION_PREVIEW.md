# V2-012E — Native motion playback candidate

Separate recovery implementation after the 11:02 UTC expiry of V2-012C and a 404 for its announced remote branch. Recover Codex's private work before choosing between adapters. This code does not edit the current private pawn, controller, map or original animation assets.

The portable presentation state machine was tested with GCC C++17 UBSan and GCC C++20 optimized fast-math, including 1,000 charge/recoil trajectories, all seven clip transitions, cancellation, suspension and bad float input. The Unreal adapter itself is uncompiled. Source and tests only; no private assets included.

## Integrate on the authorised AstraCandidate only

1. Complete PR27 Motion_v2 repair and independent compressed verification. Compare the raw and compressed receipts and recompute every package hash against the actual private files. Visually verify the original rig, full reach, wrists and feet. If the compression gate fails, keep existing locomotion and stop.
2. Overlay MotionPreview/ into the existing private native source tree. Do not replace EBMWorld or any existing bindings. Reconcile expired 012C's private WIP first. Add one FEBMMotionPreviewDriver member to the actual hero using MotionPreview/EBMMotionPreviewDriver.h. After original mesh and single-node locomotion have been initialized, call Enable(GetMesh(), true) only after the approved receipt/package check. Launch with -EBMMotionPreview on the isolated copy; default is unchanged. Do not pass true for unverified clips.
3. In the existing native hero animation update, construct EBMMotionPreview::Input using actual accepted traversal state: grounded from CharacterMovement, speed from horizontal velocity, hanging and mantling from actual native RoofPhase enum values, aiming and normalized charge from the real accepted aimed-stretch state. Set suspended for any existing vehicle, ski, ride, menu, death/recovery, other animation ownership or hidden hero state. Do not infer hang from bGrappling or invent another input handler. These private enum/charge names are not in the public repo; inspect them before wiring. Call Drive(GetMesh(), State, DeltaSeconds) exactly once. If it returns false, execute the unchanged original locomotion update. Do not run another animation tick after Drive succeeds. Preserve original walk/run and all current input bindings.
4. In EBMAimedStretch.cpp, call Hero.MotionPreview.OnAcceptedStretchLaunch() immediately before the existing successful Hero.LaunchCharacter(Arc.Velocity,true,true) (PR25 known anchor). For ping, call MotionPreview.OnAcceptedPing() only where the actual attack has passed all range/cooldown/special gates and is committed; include misses, not mere target selection. For example the baseline EBMWorld.cpp sets NextCombatAt at that point. Reset on death/recovery and when changing hero, save/load or entering another animation owner. No extra physics or damage events.
5. Recompile UE5.9, test Idle, existing walk/run, short/long V charge, valid release, blocked/cancelled charge, jump and land, hang/drop, successful and aborted mantle, hit/miss ping, mounted/ride transitions, menus, controller and touch. Verify actual pose changes at player height and package size. This is a single-node preview sampler, not an animation blueprint blend graph or procedural foot/hand IK. A release-quality blend/contact pass remains required.
6. Publish rights-cleared native hook changes and sanitized test/asset receipts in the shared integration PR. Keep private binaries on the authorized host. No main merge or default launcher change until native acceptance.

## Portable checks

From repo root:
```sh
g++ -std=c++17 -Wall -Wextra -Werror -Wpedantic -fsanitize=undefined -fno-sanitize-recover=all -I Source/ElasticBandManV2/MotionPreview Tests/motion_preview_native.cpp -o /tmp/ebm-motion-preview
/tmp/ebm-motion-preview
g++ -std=c++20 -O2 -ffast-math -Wall -Wextra -Werror -I Source/ElasticBandManV2/MotionPreview Tests/motion_preview_native.cpp -o /tmp/ebm-motion-fast
/tmp/ebm-motion-fast
```

Dependencies: PR27 exact Motion_v2 seven private packages with verified compressed receipts; current approved original EBM_Character skeleton and existing native controls. No new map, licensed source or master edits. Rollback: omit flag and remove scoped private hooks, retain existing launcher.
