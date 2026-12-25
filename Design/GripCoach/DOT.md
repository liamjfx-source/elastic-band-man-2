# Grip Coach

**The free swing hold stays in force.** This is an optional player guide for a separate native candidate. It does not change the release conditions, add a second trace, position the hero or enable the power. Use only if the free grip is already enabled in that isolated build. Native proof for a voluntary single-grip boost and an actual twin-grip crossing remains with Dot.

A yellow band measures real extension from the chest to the right grip. A blue band measures extension to the left grip when present. Empty outlines mean slack. Full segments correspond to 40% extension over the live rest length. A positive extension below one segment is still visible. The text changes with extension so colour is optional.

The twin-hand layout has a separate line for actual draw time. It uses the existing 0.84 s fraction. “Both stretched” needs both bands stretched and the ordinary combined draw threshold. A player can release earlier. This hint encourages a full draw for a beginner. The caption describes **stored stretch only**. There is no path prediction here. A blocked passage, missing support, insufficient forward speed or any gate at release still rejects the launch.

The #136 receipt measured a 617.1 cm single grip. Its 444.312 cm rest length exceeded the later 387.5 cm span. The new display would show “Loose / Move away” for that live span. A skipped long frame hides the cue until valid movement resumes. Do not use cue visibility or a captured image as evidence of a launch.

## Installation

1. Use the materialised #135 + #136 native swing with optional #142 diagnostics. Keep the current roof, wall spring and original controls. DONORS.json records the LF donor identities. Apply Tools/GripCoach/read.patch once to add a const reader only. Copy the full Source/ElasticBandManV2/GripCoach directory including sample.inl. No additional assets or imports.
2. In the private workspace, run `python Tools/GripCoach/hud.py <project-copy> <new-private-patch.patch>` outside the project. Review the generated private EBMWorld.cpp diff before use. If Dot's HUD source has moved, the only call is `if(P && P->Swing.Active()) EBMGripCoach::Draw(*this,*P,Font,W,H);` in ordinary AEBMHUD::DrawHUD after the existing arcade override and before leaving the ordinary gameplay HUD. Include GripCoach/EBMGripCoach.h there. Use the actual owning character, small font and viewport size. Keep existing layer and modal priority.
3. Add `-EBMGripCoach` only in the separate free-swing candidate. The player version stays off. No new input, log, reward, timing change, sweep, launch or save. Removing the coach flag turns off the guide. To withdraw the source, omit the reader, HUD hook and GripCoach directory together.

Dot’s release notes remain in Design/SwingRelease/DOT.md. Source only, no Astra native run or testing.
