# Ping to the yellow mark

V2-012H • Unreal Engine 5.9 • Windows first • Game Plan 01, 03–05, 10, 11, 11A, 13

Liam reported that aiming a location did not launch the character. The public main branch at `da4d6cbe88155446c84bf5cdd9e30a8a4be8d278` dispatched a world click on left press. Its player tick, character and HUD never called the existing targeted stretch driver. The controller and driver in #99 at `94a48706ad7d9e9010625c2419853631e33439cb` have those same source blobs. Dot's Play shortcut has additional unpublished input and flight code. Its exact failure is still open in [#31](https://github.com/liamjfx-source/elastic-band-man-2/issues/31).

## Playing the candidate

| Action | Result |
| --- | --- |
| Tap an object or enemy | Use the existing interaction or combat selection on release. Clicking bare ground never orders a walk. |
| Drag 8 pixels before the 180 ms hold | Orbit until release. Middle drag and wheel zoom remain available. |
| Hold left still for 180 ms, then move | Aim at actual ground or a roof. A yellow dashed foot path leads to the ring. The white line on the gauge marks required charge. Full charge takes another 900 ms. |
| Release over a ready mark | Recheck the marked support, current Elasticity, gravity, overlap, footprint and full swept capsule. Fly only if clear. |
| Release on amber, cross, wall or sky | Remain where you are. Keep holding on amber or choose another target on red. |
| Hold V, right trigger or the Ping button | Go straight to charging. V uses the pointer, trigger uses centre aim with the right stick, touch starts at centre and can drag a marker above the fingertip. Release to launch. |
| Escape or controller cancel during aim | Cancel. Focus loss, unpossess, death, attachment or another traversal also consume the gesture. Release all aim buttons before starting again. |

Right mouse is grapple, Space is the vertical jump, Q is the combat special. WASD, running, healing, zoom and selection retain separate actions. The charge gesture does not call the combat ping.

## Range

Each Elasticity level adds **18 cm** of horizontal reach and **6 cm** of height. Ground range is `12 + 0.18 × level` metres and vertical change is `8 + 0.06 × level` metres. They share an elliptical budget scaled from 32% to 100% by charge. Examples show full charge on a single axis. A rising roof uses part of the horizontal budget.

| Elasticity | Flat distance | Vertical change |
| ---: | ---: | ---: |
| 1 | 12.18 m | 8.06 m |
| 100 | 30 m | 14 m |
| 500 | 102 m | 38 m |
| 1,000 | 192 m | 68 m |

The profile's existing skill is read on aim and again on release. These are provisional values from #29. No new XP award, invisible unlock or save field is introduced.

## Source and integration

* `Source/ElasticBandManV2/EBMWorld.h` and `EBMWorld.cpp` bind the existing character, player tick, HUD, touch roles and recovery for the public game and Woodland modes. The mouse remains visible on capture. The optional #90 menu routes before gameplay when present.
* `StretchTargeting/EBMStretchTargetRules.h` and `EBMStretchTargetNative.h` own the gesture, charge, aim ray, path choice, HUD and release contract. The last displayed surface is locked in world space. The release trace cannot substitute another component or fall through to the floor below. If the character walked, recompute from the current start using the displayed clearance to that same endpoint. Recheck the path without trying alternative heights. A removed or blocked mark cancels.
* `StretchTargeting/EBMPingControls.cpp` selects one input owner. Only accepted releases call the movement owner. `StretchOwner`, `StretchChargeFraction` and `StretchFlightOwner` expose the phases already consumed by Classic Coil. A charged pose and an accepted flight are separate states.
* `StretchTargeting/EBMPingMovement.h` and `.cpp` specialise the public character's only movement component. Normal falling delegates to Unreal. During a ping, the accepted launch uses Unreal falling events and sweeps the exact sampled route, splitting long frames at segment boundaries. An obstruction or outside displacement drops the plan. At the marker ordinary gravity handles the last two centimetres and landing. No location snap, simulated input, second pawn or parallel movement tick.
* Manifest v1 uses the existing character capsule, collision channels and engine HUD font. No binary art, licensed content, level, lighting, save format, launcher or animation package changes.

## Dot's Windows handover

1. Keep the working shortcut, latest integrated map and real saves intact. Reconcile and publish the rights-cleared current controller, HUD and `EBMAimedStretch.cpp` separately. Use an isolated working copy and disposable profile. Do not copy the public world files over the expanded private version.
2. Preserve the Windows menu bridge with its hooks, atlas, ride, roof, ski, vehicle, palette and world-fall guards. On any early return that consumes gameplay call `CancelLocationPing()`. Retain one left-press path. Route the existing left handler into the shared driver, excluding UI before the gesture. Suppress competing roof orbit and unguarded click dispatch for the accepted hold only. Keep `DrawLocationPing` at the current HUD's landing cue and disable the previous cue for this gesture.
3. Keep one flight owner. The public component shows the complete movement implementation. Port its accepted-plan sweep to the existing native flight path or adopt that component as the single implementation. Feed `Decision.Plan.Path` directly, preserving the existing `LaunchCharacter` callback and the guide's `AwaitLaunch` only on acceptance. Avoid a second ballistic solve or launch. Keep #90's `Route(..., MenuBridge)` once. Do not layer the optional public route over it.
4. Build `ElasticBandManV2Editor Win64 Development` against UE 5.9 with the editor closed. Launch the current Woodland world from the isolated project with the normal combined options. The public branch itself needs no debug draw or command-line stretch flag.
5. Capture a real press, aim, release and landing at two or more skill levels, including a roof that changes from out of range to reachable. Record the selected ground point and actual landed capsule XY error. Check a short release, rapid target change, moving blocker, roof edge, slope, missing floor, click, orbit, jump, grapple, gamepad, touch, focus, pause, backpack, ride and death. Confirm flight credit only after actual ascent. Inspect capsule sweep cost at long range. Publish native evidence, integrated commit and shortcut in #31.

**Evidence boundary.** Source and GitHub publication only. Liam assigned all builds, tests, profiling and captures to Dot. No result from the earlier #29 portable checks is evidence for this branch. Standalone authority only. Moving-platform prediction and multiplayer replication remain outside this change. Roll back by omitting this branch as a unit and using the previous project and shortcut.
