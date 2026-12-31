#include "FS05Skylark.h"
#include "FS05SkylarkCar.h"
#include "FS05SkylarkRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

namespace FS05SkyRuntime
{
static bool Pair(const ACharacter* Driver, const APlayerController* PC, const UWorld* World)
{
    return IsValid(Driver) && IsValid(PC) && IsValid(World) && PC->GetWorld()==World &&
        Driver->GetWorld()==World && World->IsGameWorld() && !World->bIsTearingDown &&
        Driver->HasAuthority() && Driver->GetNetMode()==NM_Standalone && PC->IsLocalController() &&
        PC->GetPawn()==Driver && Driver->GetController()==PC && IsValid(Driver->GetCharacterMovement()) &&
        IsValid(Driver->GetCapsuleComponent()) && Driver->GetCapsuleComponent()->IsRegistered();
}

static Person SizeOf(const ACharacter& Hero)
{
    const auto* Cap=Hero.GetCapsuleComponent();
    if (!IsValid(Cap)) return {};
    return {Position(Cap->GetComponentLocation()),Cap->GetScaledCapsuleRadius(),
            Cap->GetScaledCapsuleHalfHeight()};
}

static bool OnFoot(ACharacter& Hero, APlayerController& PC)
{
    auto* Move=Hero.GetCharacterMovement();
    return IsValid(Move) && Move->MovementMode==MOVE_Walking && Move->IsMovingOnGround() &&
        !Hero.bIsCrouched && !Hero.IsHidden() && Hero.GetActorEnableCollision() &&
        Hero.GetAttachParentActor()==nullptr && Hero.GetRootComponent()->GetAttachParent()==nullptr &&
        !PC.IsMoveInputIgnored() && !PC.IsLookInputIgnored() && !Hero.IsPlayingRootMotion();
}

static Input Poll(APlayerController& PC, const FFS05SkyFrame& Frame, bool bSeated)
{
    Input In;
    auto Down=[&](const FKey& K) { return PC.IsInputKeyDown(K) || PC.WasInputKeyJustPressed(K); };
    auto Value=[&](const FKey& K) { return double(PC.GetInputAnalogKeyState(K)); };
    auto& K=In.keys;
    K.forward=double(Down(EKeys::W))-double(Down(EKeys::S));
    K.steer=double(Down(EKeys::D))-double(Down(EKeys::A));
    K.rise=Down(EKeys::SpaceBar);
    K.lower=Down(EKeys::LeftControl);
    K.brake=Down(EKeys::LeftShift);
    K.enter=Down(EKeys::E) || Down(EKeys::F);
    K.reset=Down(EKeys::Home);
    auto& G=In.pad;
    G.forward=Value(EKeys::Gamepad_LeftY);
    G.steer=Value(EKeys::Gamepad_LeftX);
    G.rise=Down(EKeys::Gamepad_RightShoulder);
    G.lower=Down(EKeys::Gamepad_LeftShoulder);
    G.brake=Down(EKeys::Gamepad_FaceButton_Bottom);
    G.enter=Down(EKeys::Gamepad_FaceButton_Top);
    G.exit=Down(EKeys::Gamepad_FaceButton_Right);
    G.reset=Down(EKeys::Gamepad_RightThumbstick);
    G.viewX=Value(EKeys::Gamepad_RightX);
    G.viewY=Value(EKeys::Gamepad_RightY);
    if (!bSeated && Frame.bUsePressed && !G.enter) K.enter=true;
    bool bTouch=false;
    for (int32 I=0; I<10; ++I)
    {
        float X=0.f, Y=0.f;
        bool bDown=false;
        PC.GetInputTouchState(static_cast<ETouchIndex::Type>(I),X,Y,bDown);
        In.touches[static_cast<std::size_t>(I)]={X,Y,bDown};
        bTouch|=bDown;
    }
    if (!bTouch && Frame.bTouchUI && Frame.bPointerTest && Down(EKeys::LeftMouseButton))
    {
        float X=0.f, Y=0.f;
        if (PC.GetMousePosition(X,Y))
        {
            In.touches[0]={X,Y,true};
            bTouch=true;
        }
    }
    if (!bTouch && bSeated && Down(EKeys::LeftMouseButton))
    {
        float X=0.f, Y=0.f;
        PC.GetInputMouseDelta(X,Y);
        In.mouseX=X;
        In.mouseY=Y;
    }
    In.wheel=double(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp))-
             double(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown));
    return In;
}

static bool Sync(FSlot& Car, const View& Orbit)
{
    auto* Actor=Car.Actor.Get();
    const auto& M=Car.Drive.motion();
    if (!Actor || !M.pose.valid()) return false;
    const auto At=Vector(M.pose.centre);
    const FRotator Heading(0.,M.pose.yaw,0.);
    // The portable solver has already swept every substep, including turns
    // and kerbs. Applying a second single chord sweep here would change it.
    Actor->SetActorLocationAndRotation(At,Heading,false,nullptr,ETeleportType::TeleportPhysics);
    if (!IsValid(Actor) || !Actor->GetActorLocation().Equals(At,.1) ||
        !Actor->GetActorRotation().Equals(Heading,.1)) return false;
    Actor->Animate(M.yoke,M.charge,M.braking,M.spin,M.fans,M.climb,M.airborne());
    Actor->Look(Orbit.yaw,Orbit.pitch,Orbit.length);
    return true;
}
} // namespace FS05SkyRuntime

struct FFS05SkyFleet::FImpl
{
    TWeakObjectPtr<ACharacter> Driver;
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<USkeletalMeshComponent> Classic;
    TWeakObjectPtr<UWorld> Level;
    FS05SkyRuntime::FSurvey Map;
    TArray<FS05SkyRuntime::FSlot> Fleet;
    FS05SkyRuntime::FPanel Panel;
    FS05SkyRuntime::FReturn Return;
    fs05::skylark::View Orbit;
    int32 Current=INDEX_NONE;
    bool bRelease=false;
    bool bInvalid=false;

    bool Build(ACharacter& Hero, APlayerController& PC, const FFS05SkySite& Site,
               FFS05SkyHooks Callbacks);
    int32 Nearby(const fs05::skylark::Person& Visitor) const;
    bool Board(int32 Index);
    bool Restore(const FTransform& Target);
    void Release(EFS05SkyReturn Result);
    void Abort();
    void Dispose();
    void Pause();
    bool Tick(double Seconds, const FFS05SkyFrame& Frame);
    bool Riding() const { return Fleet.IsValidIndex(Current); }
};

bool FFS05SkyFleet::FImpl::Build(ACharacter& Hero, APlayerController& PC, const FFS05SkySite& Site,
                                FFS05SkyHooks Callbacks)
{
    using namespace FS05SkyRuntime;
    UWorld* World=Hero.GetWorld();
    if (!Pair(&Hero,&PC,World) || !World->GetOutermost() ||
        World->GetOutermost()->GetName()!=TEXT("/Game/Quays/Maps/FS05") ||
        !IsValid(Site.Classic) || Site.Classic->GetOwner()!=&Hero || !Site.Classic->IsRegistered() ||
        !IsValid(Site.Rotor) || !Map.Load(Site,*World,MoveTemp(Callbacks))) return false;
    Driver=&Hero;
    Controller=&PC;
    Classic=Site.Classic;
    Level=World;
    // Validate empty destinations too. Ignore no actors while constructing
    // the site. In particular, never spawn on top of a walking player.
    for (int32 I=0; I<Map.Bays.Num(); ++I)
    {
        const auto& Bay=Map.Bays[I];
        Flight Trial;
        if (!Trial.park(Bay.parked(),Map.Region,Key(I),FSpace(Map,*World,Hero,nullptr,false)))
            return false;
        if (!Bay.car) continue;
        FActorSpawnParameters Spawn;
        Spawn.ObjectFlags|=RF_Transient;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Car=World->SpawnActor<AFS05SkylarkCar>(Vector(Bay.parked().centre),
                                                      FRotator(0.,Bay.heading,0.),Spawn);
        if (!IsValid(Car)) return false;
        FSlot& Entry=Fleet.AddDefaulted_GetRef();
        Entry.Actor=Car;
        Entry.Drive=Trial;
        if (!Car->Prepare(*Site.Classic,*Site.Rotor) || !Sync(Entry,Orbit)) return false;
    }
    // A later spawn can obstruct an earlier car's vertical take-off column.
    int32 Vehicle=0;
    for (int32 I=0; I<Map.Bays.Num(); ++I)
    {
        const auto& Bay=Map.Bays[I];
        auto* Parked=Bay.car ? Fleet[Vehicle++].Actor.Get() : nullptr;
        Flight Check;
        if ((Bay.car && !Parked) || !Check.park(Bay.parked(),Map.Region,Key(I),
            FSpace(Map,*World,Hero,Parked,false))) return false;
    }
    return true;
}

int32 FFS05SkyFleet::FImpl::Nearby(const fs05::skylark::Person& Visitor) const
{
    using namespace FS05SkyRuntime;
    int32 Result=INDEX_NONE;
    double Best=BoardReach+.001;
    for (int32 I=0; I<Fleet.Num(); ++I)
    {
        const auto& Entry=Fleet[I];
        const auto* Actor=Entry.Actor.Get();
        if (!Actor || Actor->IsHidden() || !Actor->GetActorEnableCollision()) continue;
        const auto& Pose=Entry.Drive.motion().pose;
        const double Distance=(Visitor.centre-Pose.centre).length();
        if (Distance>=Best || !Actor->GetActorLocation().Equals(Vector(Pose.centre),.1)) continue;
        if (Entry.Drive.canBoard(Visitor,FSpace(Map,*Level.Get(),*Driver.Get(),Actor)))
        {
            Best=Distance;
            Result=I;
        }
    }
    return Result;
}

bool FFS05SkyFleet::FImpl::Board(int32 Index)
{
    using namespace FS05SkyRuntime;
    auto* Hero=Driver.Get();
    auto* PC=Controller.Get();
    auto* World=Level.Get();
    auto* Skin=Classic.Get();
    if (Riding() || !Fleet.IsValidIndex(Index) || !Pair(Hero,PC,World) ||
        !OnFoot(*Hero,*PC) || !Skin || !Skin->IsVisible() || Skin->GetOwner()!=Hero) return false;
    auto& Slot=Fleet[Index];
    auto* Car=Slot.Actor.Get();
    if (!Car || !Map.Hooks.BeginSeat()) return false;
    // Until Current is set, no alteration of the real character is permitted.
    auto Cancel=[&]()
    {
        if (auto* Vehicle=Slot.Actor.Get()) Vehicle->Unseat();
        Map.Hooks.EndSeat(EFS05SkyReturn::Cancelled);
        return false;
    };
    if (!Pair(Hero,PC,World) || !IsValid(Car) || !IsValid(Skin)) return Cancel();
    Return={};
    Return.Foot=Hero->GetActorTransform();
    Return.Aim=PC->GetControlRotation();
    Return.ViewTarget=PC->GetViewTarget();
    const auto Person=SizeOf(*Hero);
    Return.Radius=Person.radius;
    Return.HalfHeight=Person.halfHeight;
    FSpace Scene(Map,*World,*Hero,Car);
    FSpace Fallback(Map,*World,*Hero,nullptr);
    if (!Map.Hooks.FindSafeGround(Return.Anchor) || !Fallback.SafePoint(Return.Anchor) ||
        !Car->Seat(*Skin) || !Car->DriverReady(*Skin) || !Slot.Drive.board(Person,Scene))
        return Cancel();

    Current=Index;
    auto* Move=Hero->GetCharacterMovement();
    Hero->StopJumping();
    Hero->ConsumeMovementInputVector();
    Move->StopMovementImmediately();
    Move->DisableMovement();
    Hero->SetActorEnableCollision(false);
    Hero->SetActorHiddenInGame(true);
    Hero->AttachToActor(Car,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    if (!Pair(Hero,PC,World) || Hero->GetAttachParentActor()!=Car)
    {
        Abort();
        return false;
    }
    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);
    Return.bInputHeld=true;
    PC->SetViewTarget(Car);
    Orbit={};
    Panel.Origin=int32(Slot.Drive.motion().underneath)-1;
    Panel.Destination=Panel.Prompt=INDEX_NONE;
    Panel.bApproach=Panel.bPromptLower=Panel.bMissed=false;
    Panel.Refresh=0.;
    Panel.Free.Reset();
    Panel.Controls.release();
    Panel.Zones=Layout::make(Panel.Zones.safe,true);
    return true;
}

bool FFS05SkyFleet::FImpl::Restore(const FTransform& Target)
{
    using namespace FS05SkyRuntime;
    auto* World=Level.Get();
    auto* Hero=Driver.Get();
    if (!Hero || !World || World->bIsTearingDown || Hero->GetWorld()!=World ||
        !IsValid(Hero->GetCharacterMovement()) || !IsValid(Hero->GetRootComponent())) return false;
    auto* Car=Fleet[Current].Actor.Get();
    if (Hero->GetAttachParentActor() && Hero->GetAttachParentActor()!=Car) return false;
    if (!FSpace(Map,*World,*Hero,nullptr).SafePoint(Target)) return false;
    Hero->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Hero->SetActorLocationAndRotation(Target.GetTranslation(),FRotator(0.,Target.Rotator().Yaw,0.),
                                      false,nullptr,ETeleportType::TeleportPhysics);
    if (!IsValid(Hero) || !Hero->GetActorLocation().Equals(Target.GetTranslation(),.1))
    {
        if (IsValid(Car) && IsValid(Hero))
            Hero->AttachToActor(Car,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        return false;
    }
    Hero->SetActorEnableCollision(true);
    Hero->SetActorHiddenInGame(false);
    Hero->ConsumeMovementInputVector();
    auto* Move=Hero->GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->SetMovementMode(MOVE_Walking);
    return true;
}

void FFS05SkyFleet::FImpl::Release(EFS05SkyReturn Result)
{
    if (!Riding()) return;
    if (auto* Car=Fleet[Current].Actor.Get()) Car->Unseat();
    auto* Hero=Driver.Get();
    if (auto* PC=Controller.Get())
    {
        if (Return.bInputHeld)
        {
            // Pair our increments only. Modal locks belong to their owners.
            PC->SetIgnoreMoveInput(false);
            PC->SetIgnoreLookInput(false);
        }
        if (Hero && PC->GetPawn()==Hero && PC->GetWorld()==Level.Get())
        {
            PC->SetControlRotation(Return.Aim);
            auto* View=Return.ViewTarget.Get();
            if (View && View->GetWorld()==Level.Get()) PC->SetViewTarget(View);
            else PC->SetViewTarget(Hero);
        }
    }
    Return={};
    Current=INDEX_NONE;
    bRelease=true;
    Panel.Controls.release();
    Panel.Prompt=Panel.Destination=Panel.Origin=INDEX_NONE;
    Panel.Free.Reset();
    Panel.Zones=fs05::skylark::Layout::make(Panel.Zones.safe,false);
    Map.Hooks.EndSeat(Result);
}

void FFS05SkyFleet::FImpl::Abort()
{
    if (!Riding()) return;
    bInvalid=true;
    Fleet[Current].Drive.suspend();
    auto* World=Level.Get();
    auto* Hero=Driver.Get();
    bool bSafe=false;
    if (World && Hero && !World->bIsTearingDown && Hero->GetWorld()==World)
    {
        FTransform Fresh=FTransform::Identity;
        bSafe=(Map.Hooks.FindSafeGround(Fresh) && Restore(Fresh)) ||
              Restore(Return.Anchor) || Restore(Return.Foot);
    }
    Release(bSafe ? EFS05SkyReturn::Cancelled : EFS05SkyReturn::Recover);
}

void FFS05SkyFleet::FImpl::Dispose()
{
    Abort();
    bInvalid=true;
    for (auto& Entry:Fleet)
    {
        auto* Actor=Entry.Actor.Get();
        if (Actor && Actor->GetWorld() && !Actor->GetWorld()->bIsTearingDown)
            Actor->Destroy();
    }
    Fleet.Reset();
}

void FFS05SkyFleet::FImpl::Pause()
{
    Panel.bApproach=Panel.bPromptLower=Panel.bMissed=false;
    Panel.bSuspended=true;
    Panel.Prompt=INDEX_NONE;
    Panel.Controls.release();
    if (Riding()) Fleet[Current].Drive.suspend();
}

bool FFS05SkyFleet::FImpl::Tick(double Seconds, const FFS05SkyFrame& Frame)
{
    using namespace FS05SkyRuntime;
    auto* Hero=Driver.Get();
    auto* PC=Controller.Get();
    auto* World=Level.Get();
    auto* Skin=Classic.Get();
    const bool bWasRiding=Riding();
    if (!Pair(Hero,PC,World) || !Skin || !Skin->IsRegistered() || Skin->GetOwner()!=Hero ||
        !Map.Intact(*World))
    {
        Dispose();
        return bWasRiding;
    }

    if (Frame.bSuspended || World->IsPaused() || !FMath::IsFinite(Seconds) || Seconds<0.)
    {
        Pause();
        return bWasRiding || bRelease;
    }
    const Rect Safe{Frame.SafeOffset.X,Frame.SafeOffset.Y,Frame.SafeSize.X,Frame.SafeSize.Y};
    const auto Old=Panel.Zones.safe;
    if (bWasRiding && (Safe.x!=Old.x || Safe.y!=Old.y || Safe.width!=Old.width ||
        Safe.height!=Old.height)) Pause();
    Panel.bSuspended=false;
    Panel.Zones=Layout::make(Safe,bWasRiding);
    if (!Panel.Zones.valid)
    {
        Pause();
        return bWasRiding || bRelease;
    }
    const auto Cmd=Panel.Controls.read(Poll(*PC,Frame,bWasRiding),Panel.Zones,Seconds);
    Panel.bShowTouch=Frame.bTouchUI || Cmd.device==Device::Touch;
    Panel.bShowPad=!bWasRiding && Frame.bGamepad;
    Panel.Denied=FMath::Max(0.,Panel.Denied-Seconds);

    if (!bWasRiding)
    {
        Panel.Prompt=INDEX_NONE;
        Panel.Walk={};
        if (bRelease)
        {
            bRelease=Cmd.held;
            return true;
        }
        if (!OnFoot(*Hero,*PC)) return false;
        if (Frame.bGuideOnFoot)
        {
            FVector Eye;
            FRotator Gaze;
            PC->GetPlayerViewPoint(Eye,Gaze);
            const Pose Foot{Position(Hero->GetActorLocation()),Gaze.Yaw};
            for (const auto& Entry:Fleet)
            {
                const auto* Visible=Entry.Actor.Get();
                if (Visible && !Visible->IsHidden() && Visible->GetActorEnableCollision() &&
                    Visible->GetActorLocation().Equals(Vector(Entry.Drive.motion().pose.centre),.1))
                    Panel.Walk.offer(Foot,Entry.Drive.motion());
            }
        }
        if (!Frame.bCanBoard) return false;
        Panel.Prompt=Nearby(SizeOf(*Hero));
        if (Panel.Prompt==INDEX_NONE || !Cmd.board) return false;
        if (!Board(Panel.Prompt)) Panel.Denied=2.;
        return true;
    }

    auto& Slot=Fleet[Current];
    auto* Car=Slot.Actor.Get();
    const auto Body=SizeOf(*Hero);
    const auto& State=Slot.Drive.motion();
    if (!Car || Car->GetWorld()!=World || !Car->DriverReady(*Skin) || PC->GetViewTarget()!=Car ||
        Hero->GetAttachParentActor()!=Car || !Hero->IsHidden() || Hero->GetActorEnableCollision() ||
        Hero->GetCharacterMovement()->MovementMode!=MOVE_None || !Body.valid() ||
        !FMath::IsNearlyEqual(Return.Radius,Body.radius,.01) ||
        !FMath::IsNearlyEqual(Return.HalfHeight,Body.halfHeight,.01) ||
        !Car->GetActorLocation().Equals(Vector(State.pose.centre),.1) ||
        !Car->GetActorRotation().Equals(FRotator(0.,State.pose.yaw,0.),.1))
    {
        Dispose();
        return true;
    }
    // The neutral frame must represent physical release, not a reader that
    // returned zero while it was waiting for all the fingers to lift.
    if (Slot.Drive.wantsRelease() && Cmd.held) return true;
    FSpace Scene(Map,*World,*Hero,Car);
    Panel.Scan(Map,Scene,State,Seconds);
    Approach Assist{Cmd.drive};
    if (Map.Bays.IsValidIndex(Panel.Destination) && Panel.Free.Contains(Panel.Destination))
        Assist=approachPad(State,Map.Bays[Panel.Destination],Cmd.drive,Panel.bMissed);
    Panel.bMissed=Assist.missed;
    Panel.bApproach=Assist.helping;
    Panel.bPromptLower=Assist.cue;
    const auto Result=Slot.Drive.drive(Seconds,Assist.command,Scene);
    if (Result.event==Event::ExitReady)
    {
        const FTransform Foot(FRotator(0.,State.pose.yaw,0.),Vector(Result.dismount));
        const bool bGrounded=Restore(Foot);
        if (Slot.Drive.finishExit(bGrounded))
        {
            const bool bUpdated=Sync(Slot,Orbit);
            Release(EFS05SkyReturn::Dismounted);
            if (!bUpdated) Dispose();
            return true;
        }
    }
    Orbit.update(Cmd,Seconds,State.airborne());
    if (!Sync(Slot,Orbit)) { Dispose(); return true; }
    return true;
}

FFS05SkyFleet::FFS05SkyFleet()=default;
FFS05SkyFleet::~FFS05SkyFleet() { Shutdown(); }

bool FFS05SkyFleet::Install(ACharacter& Hero, APlayerController& PC, const FFS05SkySite& Site,
                           FFS05SkyHooks Hooks)
{
#if UE_BUILD_SHIPPING
    return false;
#else
    if (!IsInGameThread() || Impl || bUpdating || !Site.bDisposableProfile ||
        !FParse::Param(FCommandLine::Get(),TEXT("FS05SkylarkQA"))) return false;
    auto NewFleet=MakeUnique<FImpl>();
    bUpdating=true;
    const bool bInstalled=NewFleet->Build(Hero,PC,Site,MoveTemp(Hooks));
    if (!bInstalled || bShutdownRequested)
    {
        NewFleet->Dispose();
        bUpdating=bShutdownRequested=false;
        return false;
    }
    Impl=MoveTemp(NewFleet);
    bUpdating=false;
    return true;
#endif
}

bool FFS05SkyFleet::Update(double Seconds, const FFS05SkyFrame& Frame)
{
    if (!Impl || !IsInGameThread()) return false;
    if (bUpdating) return true;
    bUpdating=true;
    const bool bUsed=Impl->Tick(Seconds,Frame);
    bUpdating=false;
    if (bShutdownRequested || Impl->bInvalid) Shutdown();
    return bUsed;
}

void FFS05SkyFleet::Suspend()
{
    if (Impl && IsInGameThread()) Impl->Pause();
}

bool FFS05SkyFleet::Occupied() const
{
    return Impl && Impl->Riding();
}

bool FFS05SkyFleet::Installed() const
{
    return Impl && !bShutdownRequested && !Impl->bInvalid;
}

bool FFS05SkyFleet::PilotLocation(FVector& At, double& Heading) const
{
    if (!Occupied()) return false;
    const auto& Entry=Impl->Fleet[Impl->Current];
    if (!Entry.Actor.IsValid()) return false;
    const auto& Pose=Entry.Drive.motion().pose;
    At=FS05SkyRuntime::Vector(Pose.centre);
    Heading=Pose.yaw;
    return true;
}

void FFS05SkyFleet::Draw(UCanvas& Canvas) const
{
    if (!Impl || !IsInGameThread() || !Impl->Controller.IsValid()) return;
    Impl->Panel.Draw(Canvas,*Impl->Controller.Get(),Impl->Map,Impl->Fleet,Impl->Current);
}

void FFS05SkyFleet::Shutdown()
{
    if (bUpdating) { bShutdownRequested=true; return; }
    if (!Impl) return;
    check(IsInGameThread());
    bUpdating=true;
    auto Old=MoveTemp(Impl);
    Old->Dispose();
    bUpdating=bShutdownRequested=false;
}
