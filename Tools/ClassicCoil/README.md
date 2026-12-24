# Classic Coil 01 source handoff

Approved by project lead on 24 December 2026. Astra explicitly completed authoring and handed off integration to Dot. These recipes are source-only and opt-in; no assets or native project are committed. Compilation, native import, morph/LOD verification, gameplay, save and shipping validation remain pending. Do not promote to the playable build without native verification.

# V2-010C-P • Classic Coil 01 • Dot handoff

Use only **CoilStage/Final/** for import. The earlier loose exports have superseded left/right bone labels. Everything is under the private EB2 working directory. The approved study and DetailedHeroCandidate-20261223 remain untouched. Dot owns the native slot, register update, publishing and shortcut. No Unreal build, asset import, playtest or QA is claimed here.

## Files

* Final/ClassicCoil.blend contains the weighted 47-bone rig, six shape keys, packed Classic colour and roughness, all three detail meshes and the action library. Final/CoilActions.blend is the separate animation source. Final/authoring.json and actions.json record authoring counts and clip lengths in 30 Hz intervals.
* Coil/ElasticBandManV2.uproject is the separate project copy. The native code is already in Coil/Source/ElasticBandManV2. EBMCoilAnim.h and .cpp implement the pose blend and face driver. Hooks are in EBMWorld.cpp, EBMHeroPalette.inl, EBMAlpineRidgeLift.cpp and EBMRivercrestCoaster.cpp.
* Source for publication is **CoilSource/Tools/ClassicCoil/** only. Local branch ai/codex/v2-010c-classic-coil descends from the four-model study. No commit or push. integrate.py accepts a fresh private copy named Coil and must not be run a second time. Do not publish any art, project copy or private exports.

## Import and launch

1. Build ElasticBandManV2Editor Win64 Development with the installed UE_5.9 Build.bat, -Project=<absolute path to Coil/ElasticBandManV2.uproject> -WaitMutex. Existing Engine dependencies suffice. Leave the running game alone.
2. In /Game/Characters/ClassicCoil import SK_Coil_LOD0.fbx as skeletal mesh **SK_Coil** with a new skeleton, morphs enabled, normals imported, no automatic materials or animations. Keep the bind pose, centimetre scale, no root motion. Add SK_Coil_LOD1.fbx and SK_Coil_LOD2.fbx as custom LODs 1 and 2 with the same morphs. Suggested starting screen sizes 0.45 and 0.20. Authoring counts are 230576, 84364 and 34366 triangles. Keep one material slot.
3. Import each AN_Coil_*.fbx as animation only, same skeleton, same FBX axis settings, 30 fps. Use the exact file stems as asset names in the same folder. Keep animated bone translations, especially lowerarm and hand, using Animation translation retargeting. Do not strip them to Skeleton. Check root, orientation, finger curl, foot contact and the right arm reach.
4. Create M_Classic, M_Candy, M_Ocean, M_Galaxy, M_Sunset, M_Forest in that folder. Use opaque Default Lit, skeletal mesh usage, T_<palette>.png sRGB RGB to Base Color, alpha to Specular, T_Rubber_R.png linear red to Roughness, T_Rubber_N.png normal compression to Normal. Use M_Classic on slot 0. Black cavity uses zero colour and specular. Check compression and colour bleed at distance.
5. Use the map in DetailedHeroCandidate-20261223/Saved/HeroVerifiedReceipt.json and the previous launch arguments with **-EBMClassicCoil** in place of -EBMOption1Hero. Keep -EBMRoofPilot -EBMBuildingInteractions -EBMSkiPreviewCash -EBMAimedStretch -EBMStreetCar -EBMDevTravel. Require the COIL active log and correct mesh. Failed dependencies fall back to the old character. The old EBMHeroSmoke expects SK_Option1 and a single-node animation instance and cannot certify this driver.

## Checks for Dot

Verify compile, exact six morph names Smile, Surprise, Purse, Close, Squash, Stretch (unique underscore prefixes accepted), 15 sequences and all LOD transitions. Inspect closed lip seal, black throat, head/neck overlap, grip extension, run foot slide, roof hand contact and both seat offsets under movement. Check all six colours through pick, save, restart and reload. Verify controls including Space, right mouse, V charge/blocked release/launch, climb, ski, lift and coaster boarding and restoration. Capture real native video and stills. Check frame cost and shader usage. The custom rig has its own rest pose and is not a drop-in skeleton for the previous FBX. Gameplay motion remains capsule driven. The grapple pose extends forward and does not implement target-specific hand IK. No runtime validation yet.

For regeneration only, use Python 3.13 with bpy 5.3.1, NumPy and Pillow from HeroFour/deps on PYTHONPATH. From an empty private output folder run author.py motion and then author.py using the scripts in CoilSource/Tools/ClassicCoil. The unchanged HeroFour/private/choice-1.blend is required. Normal Blender thumbnail-cache write warnings occurred outside the workspace. Both Blender documents saved.
