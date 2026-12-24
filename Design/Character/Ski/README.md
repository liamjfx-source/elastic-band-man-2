# Classic Coil on skis

**V2-010D · [#88](https://github.com/liamjfx-source/elastic-band-man-2/issues/88) · animation source for Dot · 24 December 2026**

Liam requested skiing on the current Classic Coil. Use this source with the original skeleton and the existing 15 sequences. Keep the black mouth, six facial morphs, six palette materials, LODs and normal character driver. The ski poses only key translations and quaternions on the existing 47 bones. The Unreal source reads movement, samples the additional clips and drives the existing equipment. Dot must bind the private host callbacks before it can run. No asset import, native build, performance or gameplay result is claimed here. No world or persistent data is changed.

[Playback and equipment contract](PLAYBACK.md) · [UE 5.9 hooks, fitting and rollback](NATIVE.md)

## Motion library

The [joint targets](../../../Tools/ClassicCoil/Ski/ski_poses.py) use the signed side labels and asymmetric arm lengths in [skin.py](../../../Tools/ClassicCoil/skin.py) with the armature-space solver in [motion.py](../../../Tools/ClassicCoil/motion.py). The art faces −Y with anatomical left at +X and Z up. Values are centimetres. Do not mirror the result a second time at import.

| Movement | How it should read at player height |
| --- | --- |
| Carry, CarryWalk, CarryRun | The original walking and running legs continue. The left hand balances a pair of skis at the side. The right holds both poles. Boots travel on the hips. |
| Fit, Remove | Park the poles, share the boards between hands, lower them, draw the boots forward, step in and fasten the left then right boot. Recover the poles. Reverse the contacts to pack up. |
| Ready, PolePush, Glide, Tuck | Stand sprung at rest, push through the grips at low speed, drop the hips and bring the hands in at speed. |
| CarveLeft, CarveRight | The pelvis moves inside, the inside ski leads, the outside leg loads and the shoulders counterbalance. Both skis stay parallel. |
| Plough, CheckLeft, CheckRight | At low speed the heels spread and the tips angle inward. At speed the pair edges together across the direction of travel. |
| Powder | Alternate knee absorption and a wider pole stance. Only use where the host reports off-piste snow. |
| Load, Takeoff, Air, Reach, Land | Anticipate a confirmed lip, extend on departure, bring the skis up, reach for the snow and absorb at real contact. |
| ChairBoard, ChairRide, ChairExit | Sit back, settle with feet free, move the hands to a supporting position and rise when the host clears the landing. |
| CabinBoard, CabinRide, CabinExit | Use a quieter seated pose with feet planted and hands on the thighs. Host provides the seat and floor heights. |

[Clip names, timing and looping](../../../Source/ElasticBandManV2/SkiMotion/SkiClips.inl) and [fit markers](../../../Source/ElasticBandManV2/SkiMotion/Fitting.inl) are the common definitions for authoring and playback. The interval counts are at 30 Hz. A 144-interval fitting action lasts 4.8 s and contains 145 samples including both endpoints. An interval index of zero is Blender frame 1.

## Private export by Dot

Base and rollback source is main `da4d6cbe88155446c84bf5cdd9e30a8a4be8d278`. Use its approved Classic Coil references. The following are Git blob IDs, independent of checkout line endings.

| Input | Blob |
| --- | --- |
| Tools/ClassicCoil/skin.py | `222a0d3e1aca53417944438e3e5013709592cae0` |
| Tools/ClassicCoil/motion.py | `a133dcf9b1bbda77e354a3e1038bd8714ab823a7` |
| Tools/ClassicCoil/EBMCoilAnim.cpp | `0980e40cae35b1b9efc3dda83aeb91734571ac9d` |
| Tools/ClassicCoil/EBMCoilAnim.h | `b7338e7a39cf2905f7b79abf653d87f1d38f78e5` |
| Source/ElasticBandManV2/EBMAlpineSkiGear.inl | `39e2ecb124e6ec1f2d90747f0aa324e5f0a55a0a` |

From the review checkout use Blender with its bundled NumPy and mathutils, matching the 5.x Classic Coil toolchain. Use a new private directory with an existing parent outside the game and Git. The exporter creates an empty scene and uses only the public rig recipe. Never load the master or the private character mesh into this process.

```powershell
$out = Join-Path $env:TEMP ("CoilSki-" + [guid]::NewGuid().ToString("N"))
blender --background --factory-startup --python-exit-code 1 --python Tools/ClassicCoil/Ski/author_ski.py -- "$out"
```

Retain the resulting private `CoilSkiActions.blend`, 26 animation-only `AN_Coil_Ski_*.fbx` files and `ski_actions.json` together. The manifest is written last with per-file hashes and the exact authoring source digests. A partial folder is unsuitable for import. Use a new output directory after a failure.

Use a separate UE 5.9 candidate. Import as animations only to `/Game/Characters/ClassicCoil/Ski` with each FBX stem as its name. Use `/Game/Characters/ClassicCoil/SK_Coil_Skeleton.SK_Coil_Skeleton` and the existing Classic Coil import axes and centimetre units. Preserve translations and all 30 Hz samples. Disable root motion. Do not replace the bind pose, import materials or create a second skeleton. The older `AN_Coil_Ski` and `AN_Coil_Lift` stay available as rollback. Keep private outputs and licensed gear outside the public repository.

## Ownership

Dot owns export, native assembly, fitting, import, testing, renders and any release. [#89](https://github.com/liamjfx-source/elastic-band-man-2/issues/89) owns rental and purchased inventory, transfers, saves, automatic stow and admission. [#83](https://github.com/liamjfx-source/elastic-band-man-2/pull/83) and [#84](https://github.com/liamjfx-source/elastic-band-man-2/pull/84) keep the existing backpack and named profiles. Keep #44 train seating separate and the proposed #85 gondola unavailable until approved. No asset bundle, input, controller, price, save field, map, ski physics or collision rule is changed by these files.
