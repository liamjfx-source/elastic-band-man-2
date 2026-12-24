# V2-012D — precision animation recovery

Native checkpoint PR #25 reported raw bake success but compressed Hang frame 1, spine_03 mismatch. The exact cause (compression versus translation retargeting) remains unverified. This source-only follow-up isolates both causes rather than weakening the original acceptance criteria. It is an optional recovery candidate, not a promoted animation set.

The UE5.9 animation compression reference documents the bitwise-only codec and uncompressed per-track formats: https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-compression-codec-reference-in-unreal-engine

## Run on the existing isolated AstraCandidate

Keep the original player, skeleton, walk/run, Motion_v1, private stretch preview, high-poly master, map, saves and launchers. Do not regenerate the world or change the project-wide compression/retargeting settings. Confirm exclusive native host before use.

Copy only Content/Python/ebm_motion/repair_compression.py from this branch into the same generator directory in the candidate. Run the existing UnrealEditor-Cmd Python commandlet from the motion README, substituting this script and environment variable EBM_MOTION_REPAIR_MODE. Run separate processes in this order:

1. diagnose (read only): all seven Motion_v1 raw clips must validate against the exact original generator and rig. Record Hang frame 1 raw/compressed, retarget enabled/disabled, local and component-space errors. Diagnostic disabled-retarget poses never count as acceptance.
2. repair: create /Game/Characters/EBM/Motion_v2/BCS_EBM_Precision using the BitwiseCompressOnly codec and unquantized translation, rotation and scale. Duplicate the seven validated source animations into Motion_v2 and assign this sequence-specific profile. Do not alter the original assets or settings. All seven raw pose checks must pass before reporting a complete repair. A partial failure can leave new private packages; retain them and retry on a fresh staging copy rather than overwrite. If the reflected API is unavailable, stop and record it; do not substitute global settings.
3. verify: in a fresh commandlet process, check profile, original and output hashes and evaluate all seven sequences using the unchanged compressed, retarget-enabled acceptance criteria. The original 1.87x reach, endpoint and timing gates remain. A failure at Hang still blocks promotion. Inspect diagnostic JSON to determine next retarget investigation; never change the original skeleton just to pass.
4. Compare the two passed receipts via Python (with Content/Python on PYTHONPATH): import ebm_motion.repair_compression.compare and pass the parsed repair and verify JSON. Keep receipts and packages private. Record exact hashes and native test evidence in the register/PR.
5. Only if compressed verification and visual QA pass, V2-012C playback owner may point the adapter at Motion_v2. Test real held stretch and recoil, early release/cancel, jump and land, hang/drop, mantle, combat ping, idle/walk/run, feet/hand contacts and no input regressions. Profile memory and package size: precision codec intentionally prioritises fidelity; mobile optimisation is separate.

Portable guard test: python -m unittest discover -s Tests -p test_motion_repair.py -v. Tests cover receipt gates and output non-overwrite, not native compression. Native execution and portable test execution were not performed in this cloud task.

Rollback: keep the original Motion_v1, existing native controls and known-good launcher. Never promote this recovery set by name alone. No licensed binary or asset is uploaded by this source PR.

## Manifest

Task V2-012D; base PR #25 0defdc783cb1f1602b8f3053be613af7878a9f57; no map changes. Input dependencies: existing private EBM_Character and skeleton, EBM_Walk, EBM_Run, seven Motion_v1 sequences from the exact generator in PR25. Outputs: private Motion_v2/BCS_EBM_Precision and AN_EBM_Idle, Jump, Land, Hang, BandPing, Mantle and Stretch. Receipts: Saved/EBMMotion/Motion_v2_<UTC>.json. No new third-party asset or purchase.
