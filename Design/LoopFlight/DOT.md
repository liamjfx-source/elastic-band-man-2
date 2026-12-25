# A band you can follow from the hand

Keep Dot's accepted #113 firing animation, the joined #145 Battle equipment code and the current connected character. This is the short-lived rubber loop that leaves the palms. Ping still resolves the attack immediately. The curve has no hit callback, projectile pawn, collision, overlap, shadow, saved state or rule for awarding damage.

| Equipment at shot acceptance | Visible behaviour |
|---|---|
| Standard | Yellow and red rolled band with a dark wrap. A special opens into a wider ice-blue loop. |
| Kite | A mint chevron rolls into a diamond with a sideways sweep. |
| Hammer | A broad weighted orange edge lifts higher, then flattens. |
| Shuttle | A narrow blue ring spins faster and arrives earlier. |

The same style remains readable on a special. A miss veers to the side, folds and drops. A successful hit opens a short ring towards the camera side of the contact. A critical produces a pointed outline. Specials and critical hits can have a smaller inner echo. All are consequences of the one actual Strike result.

## Dot's connected candidate

1. Use the current #155 copy with #113's BandShot pose, #135's interruption owner and #145's actual Kit.Roll. Keep #153 if present. If also fitting #156, stage its FieldHands adapter first. Preserve the actual boarding guard, unified stretch, hanging, skiing and the current input profile. Copy only the five new LoopFlight C++ files into the module. SplineMesh is an Engine component. No extra renderer or physics plugin is needed in the game.
2. Run `python Tools/LoopFlight/host.py PRIVATE_COPY OUTSIDE_COPY/flight.patch` with Python 3.10+ for a private review patch. It refuses an existing diff, duplicated hooks and an unexpected fire sequence. Keep that diff local. Include LoopFlight/EBMLoopFlight.h before the generated header. Append UEBMLoopFlight::Cancel(*this) inside the existing CancelElasticPowers. Directly after BandShot.Fire and before the miss return or HP change, use `if(!UEBMLoopFlight::Accepted(*this,Strike,Kit.Launcher))` around **only** the old DrawDebugLine call. Preserve #113 even when this option is off. No trigger belongs on a button, pending special, health change or defeat.
3. Put #104 forms.py and materials_editor.py from 3843b8a736fe376f4d3a74446e413ceb8fd020ef in the sibling Tools/Meridian directory. Use the new Tools/LoopFlight/import_editor.py in a disposable Geometry Script and Python editor copy with play stopped and a fresh /Game/Generated/LoopFlight/L01. It builds five original 1 m spline strips and a single opaque vertex-colour material with spline usage. Keep the shader permutation and all L01 packages in the candidate cook. The art script never opens a level. Keep a partial library untouched and retry in a fresh copy.
4. Use `-EBMLoopFlight` alongside the current Classic Coil and unified stretch options in the isolated build. `-EBMSimpleLoops` drops the secondary impact trace, as on Android and iOS. No dependency on any district or held feature. Each strip is requested once when first worn and fired on a pawn. A missing strip or unsuitable hero leaves the original host fallback intact. Omit the flag for rollback or remove only this adapter and its files from the separate copy.

## Presentation limits and native work

The measured hand and middle bases follow #113 through the draw. Four joined cubic segments make one band with a shared tangent at each seam. A simple shot uses four recyclable components, with at most eight for a desktop echo. Their local centre moves with the loop. Travel samples the original accepted world point, including the last shot against a defeated guard. A new obstruction, body transition, changed profile, cancelled cue, stop or hitch may suppress a visual. The sight query covers the segment centre. A very wide outer rim can still clip nearby scenery. A final hit can hide the opponent before the ring arrives. The presentation never delays gameplay to keep that opponent visible.

Dot still needs an actual normal shot, a miss, an accepted special and a critical in the joined build. Include a close guard, long range, a final hit, a queued special, a fast repeat, a ledge, boarding and a profile switch. Confirm that the old ray is absent on a valid loop, that damage and XP occur only once, that no second purchase or energy change occurs, and that the original wrist pose remains intact. Inspect the material, joins, small-screen readability, first-use cost and frame cost in the renderer. The previous #113 video supports only the existing rig. Astra performed no native import, builds, fitting, checks or capture.
