# Dot's integration notes for #88

**Authoring scope only.** The new headers are inert until you opt in on a private UE 5.9 candidate. The standing mesh, original 15 clips, alternate hero, armature, transfer owner and live game remain intact. The [library and export instructions](README.md) identify the source revision. The [playback rules](PLAYBACK.md) explain the signals. Preserve the current development build and saves during review.

## Bring in the source

Use the full `Source/ElasticBandManV2/SkiMotion` directory with the current private module. It contains headers and two macro tables only. Use the existing Core, CoreUObject and Engine dependencies. Do not add an editor plugin, a new gameplay tick, a second animation blueprint, a mesh import or a second ski inventory. Keep the folder path and the action asset stems unchanged.

Keep this opt-in until the destination has the approved assets and the outstanding native reviews below. Gate installation in the private candidate with a local startup flag such as `-EBMCoilSkiMotion`. Keep Classic Coil's normal installer. The following are hook points for the version in Tools/ClassicCoil and its private counterpart. Reconcile local revisions at the named functions. The public EBMWorld.cpp alone is an older, incomplete host.

### 1. Bind the existing animation proxy

In `EBMCoilAnim.h`, include `SkiMotion/CoilSkiSignals.h` **above** `EBMCoilAnim.generated.h`. Keep the generated header last. Add a non-reflected `CoilSki::FDriver SkiMotion;` member to each `UEBMCoilAnim` instance. Expose it to the existing game-thread hook and `FCoilProxy`. After the normal install and skeleton selection, use the following opt-in call.

```cpp
if (FParse::Param(FCommandLine::Get(), TEXT("EBMCoilSkiMotion")))
{
    const bool Available = Anim->SkiMotion.Enable(Mesh);
    UE_LOG(LogTemp, Display, TEXT("Classic Coil ski layer available=%d"), int32(Available));
}
```

A failed enable keeps the old driver. It must never reject the normal hero. Load once at the approved staging point. This adds a separately owned set of strong references, so the base clip table, original ski sequence and 15-clip contract stay unchanged. The library checks the names and parents of the four chains, 47-bone root, skeleton identity, durations, paths and root motion. Keep it alive while a proxy can still be evaluating. Add the folder to the private cook's explicit animation asset list before any packaged trial, since string lookups alone do not guarantee cooking.

In `FCoilProxy` add `CoilSki::FOverlay SkiLayer;` and these two calls.

```cpp
// At the end of PreUpdate, on the game thread, after Alpha is assigned.
Anim->SkiMotion.Capture(SkiLayer);

// At the end of Evaluate, after the existing NowClip/LastClip blend,
// immediately before the final return true.
SkiLayer.Apply(Output);
```

Leave `Drive` and its face clamps active. Preserve the existing walk/run and normal `Ski` choice as the base. Never use the single-node `HoldSkiPose` branch for Classic Coil. Workers only sample retained sequences and the snapshot supplied in PreUpdate. Pose mixing only writes skeletal transforms. It leaves curves, morphs, material assignments and actor movement to their existing owners. Blended ankle and wrist targets are solved in component space to limit sliding during pose changes. Missing chains on a reduced LOD skip the limb correction. The small slope correction pivots the visual pose under the capsule and decays during takeoff.

### 2. Read the accepted state and bind existing props

The host's `EBMAlpineSkiGear::FSkiState` already has `Bits[2][6]` for left then right and board, binding, shell, cuff, buckle, pole. Call `Anim->SkiMotion.BindKit(S.Bits)` when those existing components become ready and once after any replacement or animation-instance change. Do not bind every tick. Call `ReleaseKit()` before DestroyVisuals, pawn destruction, mesh replacement or unloading a region. The host still owns component lifetime. If binding failed, keep the original visual logic and the authoritative stow rules.

Collect one observation from the already committed state. The following fragment assumes an accepted `EBMSkiEquipment::Kit CommittedKit` from #90. High Ridge and Zermatt both use the same inventory decision. In an older candidate use its equivalent validated result. Never add a new quantity or change a fee from this layer.

```cpp
CoilSki::FObservation Event;
Event.Equipment = CoilSki::Presentation(CommittedKit.HasKit(), TransitStowed, S.bMounted);
Event.Right = Right;
Event.Forward = Forward;
Event.Brake = bBrake;
Event.OffPisteSnow = OnConfirmedPowder;
Event.HigherPriorityPose = OtherPoseOwner;
Event.Reset = Discontinuity;
Event.Anticipation = NextLipLoad;
Event.SecondsToGround = ProjectedContactSeconds;
Event.Centre = CurrentSurface;
Event.UnderSki[0] = LeftSurface;
Event.UnderSki[1] = RightSurface;
const bool OwnsGear = Anim->SkiMotion.Observe(Hero, Event, Dt);
```

Supply `OtherPoseOwner` for grapple, charging, aimed flight, roof, death, vehicles or other overriding actions. Ordinary mounted jumps still use the ski layer. `TransitStowed` comes from the approved boarding and transfer flow, including the chair, train and gondola. Reject mount/release requests using existing game rules before advancing animation. Preserve the true post-movement actor heading and the controller values that were actually applied. The motion adapter reads speed and signed cross-heading velocity from the character. When there is no reliable powder classification use false. A generic powder effect on a groomed run is insufficient evidence.

Call Observe once per character after the movement decision and before proxy capture. Consolidate the separate unmounted, externally held and mounted visual branches in the private host to avoid double advancement. Preserve return values, motion calculations, jump authorisation, messages and camera behaviour. Retain the old placement only when Observe returns false and kit display is allowed. Clear a held/absent kit even on the fallback. In particular, the original `InAlpine` name gate does not by itself implement cross-region ownership. The #89 host must create and restore gear only where the actual admitted character can present it.

### 3. Timing, ground and equipment

Use the optional [signal helpers](../../../Source/ElasticBandManV2/SkiMotion/CoilSkiSignals.h) with data the host already owns.

* Near the existing `TryPisteJump` eligibility and cached lip loop, take the largest result of `LipPreparation(Hero.GetActorLocation(), HalfHeight, Move.Velocity, Lip->GetActorLocation(), Lip->GetActorForwardVector(), Eligible)`. Recompute from zero every frame. Eligibility includes real support, approach, brake and cooldown checks. This cue only preloads the knees. It cannot change velocity, trigger a jump or consume the lip.
* A reliable landing sample can supply `TouchdownSeconds(CapsuleBase, Velocity, Move.GetGravityZ(), Landing)`. Use a current, reachable, walkable plane under the expected path. Without one use −1. Reaching anticipates the ground. Support from the movement component alone starts the actual impact response.
* A `CoilSki::FContact` contains world point, normalised upward normal and validity. Leave it default-constructed on a miss. Prefer the actual surface observed under the boots. The centre falls back to the current walkable floor. Each board can receive its own sampled height. No tracing, teleport or adjustment of the collision capsule is performed by these headers.
* Once the skeletal mesh has finalised its bone transforms, call `Anim->SkiMotion.Present()` on the game thread. A component tick ordered after this skeletal component, or the engine's bone-finalisation callback with lifetime-managed removal, is suitable. Call once for the displayed pose, including an interrupted fit. Skip legacy placement in the same frame. A second call to Observe here would advance the clock twice. Never access sockets on the animation worker.
* Ground alignment uses the support normal, the current hero heading and a visual-only height correction limited to 16 cm. It cannot make a poorly supported route safe. If the driver loses the kit, rebind only after the components are valid again. Use a fresh character driver after changing skeletons.

### 4. Confirmed seats

`UEBMCoilAnim::Seat` creates a separate skeletal component. A single-node mesh calling `PlayAnimation(Lift, true)` has no Coil proxy. For the new seat clips give that **temporary rider** its own instance of the existing Coil class and initialise its ordinary base clip table first. Use this inside a private seat setup path only after the transport confirms the mount. Preload the library at a safe point. Retain the lift fallback if the seat cannot use it.

```cpp
// Inside UEBMCoilAnim::Seat after seat registration. Skip the coaster path.
bool UsingSeatOverlay = false;
if (!bCoaster && FParse::Param(FCommandLine::Get(), TEXT("EBMCoilSkiMotion")))
{
    SeatMesh->SetAnimInstanceClass(StaticClass());
    if (auto* SeatAnim = Cast<UEBMCoilAnim>(SeatMesh->GetAnimInstance()))
    {
        SeatAnim->Clips = Clips;
        SeatAnim->Current = FName(TEXT("Lift"));
        SeatAnim->Clock = 0.f;
        SeatAnim->Blend = 1.f;
        UsingSeatOverlay = SeatAnim->SkiMotion.Enable(SeatMesh, true);
    }
}
if (!UsingSeatOverlay)
    SeatMesh->PlayAnimation(Clips.FindChecked(bCoaster ? FName(TEXT("Coaster")) : FName(TEXT("Lift"))).Get(), true);
```

Keep the standing driver's existing facial updates directed to its Rider component. Use the same palette and any permanent mouth material slots. Do not run the normal character Drive on the temporary seat instance. During each confirmed chair or cabin update feed its **own** driver, supplying the actual transition and clearance from the host.

```cpp
CoilSki::Seat RideState;
RideState.Vehicle = IsCabin ? CoilSki::Ride::Cabin : CoilSki::Ride::Chair;
RideState.Confirmed = SeatAttachmentSucceeded && TransitStowed;
RideState.State = ConfirmedStage;
RideState.Progress = TransitionFraction;
RideState.SeatedSeconds = SecondsSinceSeated;
RideState.ExitCleared = SafeStandAndExit;
SeatAnim->SkiMotion.ObserveSeat(RideState);
```

At an instant chair attach pass Riding and start the seated clock at zero. A measured boarding window can use Boarding from 0 to 1. Rising requires a real pre-cleared standing position. On obstruction return to Riding until the host can safely release. The character remains attached until the original host completes its dismount. Use the host's chair placement. For #85 the cushion reference is a seat anchor, never the player's capsule centre. Fit hip offset, foot support, handrails, cabin roof and neighbouring seats in the private candidate. The train uses its own calibrated #44 seat and is excluded from this hook.

## Review and rollback

Dot owns this stage. In an isolated copy with the actual approved material and hero, inspect both behind and from the side at player height. Capture the candidate, map, package paths, export manifest, timings and exact source revision with each result.

1. Observe a hire and an owned kit independently. Walk and run, turn on a gradient, interrupt fit and removal, and inspect the board tails, cuffs, grip contact and bindings. Watch the left boot before right and the reverse sequence. Verify a failed hire or mount never begins a new fitting.
2. Compare straight gliding, pole push and tuck at different measured speeds. Steer both directions through a heading wrap. Check lead ski, long outside leg, counterbalance and neutral recovery. Inspect wedge tip separation on slow brake and parallel skid on fast brake.
3. Use a real jump lip, a drop without a lip and an off-piste surface. Check release of the previous bank, grounded landing, both ankle contacts and pole plant. Check mixed support and a lost contact response. Confirm no animation can fire the jump or change traction.
4. Stow on each approved transport and after a declined trip. Keep the rail and coaster poses intact. Check a blocked exit, cancellation and real ground release, then restore the correct kit with no duplication. Check two named saves with different ownership. A proposed cabin remains unavailable until its site and service are approved.
5. Check all six palettes, dark mouth, legacy non-ski actions, controller and camera. Inspect LOD changes and measure animation cost on the target hardware. Confirm missing clips, missing skeleton, missing kit and world reload recover safely before considering promotion.

The published headers have no load hooks of their own. Disable the private opt-in and use the original 15-clip path for the immediate comparison. Remove the private call sites, callback and new action folder from the isolated candidate for full rollback. Preserve the user's existing build, named adventures, old ski kit, rail, mouth fixes and inventory work. Keep generated art and native evidence private according to project rules.
