# Next playtest | visible stretch on Classic Coil

Liam's priority acknowledged. Include the pose layer in the same isolated build as the unified aimed stretch. #103 already owns input, the marker, trajectory, sweep, impact, launch and tutorial witness. Its current Classic Coil Stretch clip selects a crouch and a backswing with ordinary arm lengths. This addition extends the actual rig during that clip, release, flight, grapple and recovery.

## Ledge correction on top of e3bd88c

Dot reports the previous e3bd88c built in UE 5.9 and bound 47 bones. Its unmodified Hang pose was rejected. This revision changes the two CoilStretch headers. Keep all four original proxy additions. **Do not reapply classic_coil.patch if already integrated.** No reimport or reach changes.

1. Replace the two CoilStretch headers with this revision in the isolated copy. For a source diff against the prior head see Tools/CoilStretch/hang_from_e3bd88c.patch. Use one method to stage the headers.
2. In the expanded EBMWorld.h add this plain public C++ state beside the existing AEBMCharacter RoofHang. No UPROPERTY or saving.

~~~cpp
FVector CoilGripEdge=FVector::ZeroVector, CoilGripOut=FVector::ZeroVector;
~~~

3. At the accepted native RoofHang assignment, preserve its existing offset and sweeps. Copy the exact same unshifted contact and outward wall normal to the same character. Prefix with the receiver used by RoofHang if outside the character. See Tools/CoilStretch/hang_contact.inl.

~~~cpp
CoilGripEdge=Edge;
CoilGripOut=Out.GetSafeNormal2D();
~~~

The two wrists are fixed 19 cm either side of the actual lip centre, 4 cm out and 2 cm above, with the fingers curling over it. The shoulder centre hangs 27 cm outside the face and about 112 cm below the lip. It travels roughly 34 cm peak to peak as both arms lengthen and shorten. The legs point down and extend about 1.22 to 1.68 times their original length, slightly behind the upper body, with extra spring on catch. These are visible pose dimensions for the 170 cm rig. They do not change capsule height, RoofHang, clearance, movement, jump reach, collision or the climb path. The grip is never inferred from the camera, the current palm pose or guessed roof coordinates.

This only controls ERoofPhase::Hang and clears immediately at any other phase. The native approach, release and climb remain authoritative. Dot should inspect the side view, both palms and head clearance at both motion extremes, the first and last Hang frame, and visual clearance beneath low ledges. Hands use the centre tangent of the accepted edge. The deeper visual feet can reach below the collision capsule. No native visual acceptance of this revision yet.

## Short integration

1. Use Dot's expanded private #103 donor, ai/dot/v2-012h-zermatt-stretch-reconcile at a11f4d6a5f9c0482c7ef705c3f155723a48514c0, or its reconciled successor with the same driver. Preserve HUD, menus, Woodland, Zermatt and independent local changes. Bring across only the two Source/ElasticBandManV2/CoilStretch headers beside StretchTargeting. Keep the donor's EBMWorld files, EBMPingMovement, Classic Coil and native assets.
2. Apply Tools/CoilStretch/classic_coil.patch to the existing Source/ElasticBandManV2/EBMCoilAnim.cpp on the duplicate. It is a four-site diff against the #103 Tools/ClassicCoil/EBMCoilAnim.cpp model, Git blob 0980e40cae35b1b9efc3dda83aeb91734571ac9d. It leaves the anim class header and generated code alone. No FBX, clips, material, level, poseable mesh, retarget or new driver import. Do not rerun the old generic Classic Coil installer.
3. If that file has evolved, reconcile exactly the four additions below. Preserve the private pose blending order and all existing palette, seat, ski and permanent-mouth fixes. Keep the actual hero installed through UEBMCoilAnim::Install and Drive. The symbols consumed from #103 are AEBMController::UnifiedStretchEnabled, PingDriver.State and Preview, StretchOwner, StretchChargeFraction, bMiniMapExpanded, bKeyMarkerSettingsOpen and UEBMPingMovement::InPing and Destination. If a later donor has private controller fields, grant friendship to EBMCoilReach::FPlayer after a namespace forward declaration or give equivalent const access to those fields only.
4. Dot owns the closed-editor UE 5.9 build, visual inspection and candidate deployment. Use the existing launch arguments including -EBMClassicCoil -EBMUnifiedStretch. This layer is on by default with both. -EBMNoStretchPose disables only the new pose. Keep the prior candidate and its shortcut intact. Do not install on the live session.

~~~cpp
// With the normal includes
#include "CoilStretch/CoilStretchPlayer.h"

// One value member inside FCoilProxy
EBMCoilReach::FPlayer Reach;

// At the end of FCoilProxy::PreUpdate after the authored clips were captured
Reach.PreUpdate(Instance->GetSkelMeshComponent(),
                !NowClip || Anim->Rider.IsValid() || Anim->Current==TEXT("Ski"),Dt);

// FCoilProxy::Evaluate after the base blend, before the successful return
Reach.Apply(Output.Pose);
~~~

With a #92/#94/#96 on-foot layer, also pass an active ski takeover as bOtherPose and do not evaluate both over the same bones. Never install on the temporary seat, R48 rider, hidden pawn, other skin or proxy block. The layer uses the per-instance rig and checks the required named parent chains on the 47-bone asset. It drops a whole frame's overlay if a required bone is absent from that compact pose. Keep upper and lower limbs, collars, hips, all three spines, neck, head and the end-effectors in the playable LODs.

## What the player should see

- During a hold the torso compresses while the left hand sights the actual mark. The right arm winds back with increasing tension. Turning the aim changes the shoulders, elbows and wrists. Blocked or out-of-range previews limit the pull. Cancelling relaxes the pose over 130 ms.
- Only an active checked movement arc drives release. A hand swings around the outside, both arms extend and the lower body trails. The motion uses actual capsule progress along the checked arc, including vertical velocity for near-vertical arcs. Its direction follows the derivative of the same path. No second flight, teleport, steering, unconfirmed reward or new input.
- The arms shorten and the legs return to the existing feet before arrival. The actual movement floor event drives a 360 ms compression and recoil over Land. A stopped flight falls back to ordinary falling. The existing grapple uses a separate right-palm reach limited to 218 cm toward the real anchor. The tether still covers remote distances.
- Spine and limb scaling follows the local long axes of the bound skeleton. The solver shortens or elongates each segment, bends each joint and compensates downstream scale. Palm, finger, shoe, head and face sizes remain authored. Root, capsule, XP and mouth curve limits are unchanged. Only hanging offsets the visual pelvis.

## Native evidence outstanding

Expect EBM_COIL_REACH rig=bound bones=47 on the local hero. The optional Verbose LogTemp flight and floor lines help correlate the clip with the real launch. These marks alone cannot demonstrate visual quality. Dot should check real side/front and rear views, charge cancellation, two landing heights, blocked flight, walls, interrupted input, grapple release, ordinary run/jump, map, kit and rider transitions. Inspect shoulders, hand twist, camera, mouth, numerical fit and visible gaps across the actual runtime LODs. The two hand probes limit visible reach near surfaces. They approximate the shoulder origins, do not make the fingers physical and cannot guarantee against clipping in close quarters. Bounds expand only during a pose and return to #44's 1.35 on exit. All visual tuning remains provisional.

Astra ran no tests, scripts for asset generation, builds, Unreal, QA or screenshots. No native appearance or playable release is claimed. To remove the source, reverse those four additions on the isolated copy and omit the headers. Retain #103.

