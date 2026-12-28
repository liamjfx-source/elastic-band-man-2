#include "FS01.h"
#include "FS01Trip.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

AFS01Mode::AFS01Mode()
{
    DefaultPawnClass=AFS01Visitor::StaticClass();
    HUDClass=AFS01Guide::StaticClass();
}

AFS01Visitor::AFS01Visitor()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(34.f,88.f);
    BaseEyeHeight=68.f;
    UCameraComponent* Eyes=CreateDefaultSubobject<UCameraComponent>(TEXT("Visitor"));
    Eyes->SetupAttachment(GetCapsuleComponent());
    Eyes->SetRelativeLocation(FVector(0.,0.,68.));
    Eyes->bUsePawnControlRotation=true;
    Eyes->FieldOfView=84.f;
    bUseControllerRotationYaw=true;
    GetCharacterMovement()->JumpZVelocity=510.f;
    GetCharacterMovement()->AirControl=.28f;
    GetCharacterMovement()->MaxStepHeight=43.f;
    GetCharacterMovement()->BrakingDecelerationWalking=2500.f;
}

void AFS01Visitor::BeginPlay()
{
    Super::BeginPlay();
    Trip=MakeShared<FFS01Trip>();
    Trip->bLoaded=Trip->Open(*GetWorld());
    if (!Trip->bLoaded)
    {
        UE_LOG(LogTemp,Error,TEXT("FS01 walk held. Check the guide, cold project identity and map actors."));
        GetCharacterMovement()->DisableMovement();
        return;
    }
    Trip->Say(TEXT("Welcome to Mill Island. Follow the gold arrow to a fallen log."),6.);
}

void AFS01Visitor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (Trip) Trip->Close();
    Trip.Reset();
    Super::EndPlay(EndPlayReason);
}

void FFS01Trip::Say(const FString& What,double Duration)
{
    Notice=What;
    Until=Seconds+Duration;
}

const FFS01Stop* FFS01Trip::Stop(const FString& Id) const
{
    return Stops.FindByPredicate([&Id](const FFS01Stop& S){return S.Id==Id;});
}

int32 FFS01Trip::Nearby(AFS01Visitor& Visitor) const
{
    int32 Best=INDEX_NONE;
    double Distance=1.e12;
    const FVector Floor=Visitor.GetActorLocation()-FVector(0,0,Visitor.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FS01Access),true,&Visitor);
    for (int32 K=0; K<Stops.Num(); ++K)
    {
        const auto& S=Stops[K];
        if (FMath::Abs(Floor.Z-S.Point.Z)>95.) continue;
        const double D=FVector::DistSquared2D(S.Point,Floor);
        if (D>FMath::Square(S.Radius) || D>=Distance) continue;
        // A shop above, an exterior wall and a closed display window must never
        // be valid shortcuts to the other side of the shop counter.
        if (Visitor.GetWorld()->LineTraceTestByChannel(Floor+FVector(0,0,148),S.Point+FVector(0,0,135),
                                                      ECC_Visibility,Query)) continue;
        Distance=D;
        Best=K;
    }
    return Best;
}

FString FFS01Trip::Prompt(int32 Index) const
{
    if (!Stops.IsValidIndex(Index)) return FString();
    const FFS01Stop& S=Stops[Index];
    if (S.Kind==TEXT("stamp")) return S.Caption+(Stamps.Contains(S.Data)?TEXT("  /  stamped"):TEXT("  /  stamp +25"));
    if (S.Kind==TEXT("gate")) return S.Caption+TEXT("  /  future departures");
    if (S.Id==TEXT("D14")) return TEXT("Thread & Timber  /  finish a timber order +8");
    if (S.Id==TEXT("D15")) return TEXT("Offcut Counter  /  sell timber +4");
    if (S.Id==TEXT("D60")) return TEXT("Postcard Counter  /  collect four stamps");
    if (const auto* Room=Rooms.Find(S.Id))
    {
        if (Room->Price>0)
            return Room->Name+TEXT("  /  ")+Room->Item+(Purchases.Contains(S.Id)?TEXT("  (owned)"):
                       FString::Printf(TEXT("  %d coins"),Room->Price));
        return Room->Name+TEXT("  /  read the shop card");
    }
    return S.Caption;
}

FString FFS01Trip::Destination() const
{
    const auto* S=Stop(Goal);
    if (!S) return TEXT("Explore");
    if (const auto* R=Rooms.Find(Goal))
        return Goal+TEXT("  ")+R->Name;
    return S->Caption;
}

FVector FFS01Trip::GuidePoint() const
{
    if (const auto* S=Stop(Goal)) return S->Point;
    return Home;
}

void FFS01Trip::Advance()
{
    if (Goal==TEXT("wood")) Goal=TEXT("sawmill");
    else if (Goal==TEXT("sawmill")) Goal=TEXT("ToBellford");
    else if (Goal==TEXT("ToBellford")) Goal=TEXT("D14");
    else if (Goal==TEXT("D14")) Goal=TEXT("D01");
    else if (Goal==TEXT("D01") || Goal==TEXT("D60") ||
             (Stop(Goal) && Stop(Goal)->Kind==TEXT("stamp")))
    {
        Goal=bStampsDone?TEXT("D13"):TEXT("D60");
        for (const TCHAR* Id : {TEXT("square"),TEXT("mags"),TEXT("canal"),TEXT("arcade")})
        {
            const auto* S=Stop(Id);
            if (S && !Stamps.Contains(S->Data)) {Goal=Id;break;}
        }
    }
    else if (Goal==TEXT("ToIsland")) Goal=TEXT("camp");
}

bool AFS01Visitor::Land(const FVector& Floor,double Yaw,const FString& LowerSite)
{
    if (!Trip || !Trip->bLoaded || !GetWorld() || Floor.ContainsNaN() ||
        FMath::Abs(Floor.X)>104000 || FMath::Abs(Floor.Y)>132000) return false;
    if (LowerSite.IsEmpty())
    {
        if (Floor.Z<400.) return false;
    }
    else
    {
        const auto* Approved=Trip->Stop(LowerSite+TEXT("Down"));
        if (!Approved || Approved->Kind!=TEXT("lift") || !Trip->Below.IsEmpty() ||
            !Floor.Equals(Approved->Landing,.01) || Floor.Z!=-3050.) return false;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FS01Landing),true,this);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Floor+FVector(0,0,76),Floor-FVector(0,0,66),
                                             ECC_Visibility,Query)) return false;
    const AActor* OwnerOfFloor=Hit.GetActor();
    if (!OwnerOfFloor || !OwnerOfFloor->ActorHasTag(TEXT("FS01_Block")) || Hit.bStartPenetrating ||
        Hit.ImpactNormal.Z<.83 || FMath::Abs(Hit.ImpactPoint.Z-Floor.Z)>44.) return false;
    const auto* Capsule=GetCapsuleComponent();
    const double Half=Capsule->GetScaledCapsuleHalfHeight();
    const FVector Center=Hit.ImpactPoint+FVector(0.,0.,Half+5.);
    if (GetWorld()->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Pawn,
           FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius()+2.f,float(Half+1.)),Query)) return false;
    // The origin remains occupied until the actual dry destination clears.
    const FRotator Heading(0.,Yaw,0.);
    if (!TeleportTo(Center,Heading,false,true)) return false;
    if (Controller) Controller->SetControlRotation(Heading);
    auto* Move=GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->SetMovementMode(MOVE_Walking);
    Trip->Below=LowerSite;
    Trip->bBike=false;
    Trip->At=INDEX_NONE;
    Trip->NextDetail=0.;
    return true;
}

void AFS01Visitor::Recover()
{
    if (Land(Trip->Refuge,Trip->HomeLook.Yaw) ||
        Land(Trip->Home-FVector(0,0,132),Trip->HomeLook.Yaw))
        Trip->Say(TEXT("Back on Mill Island. Your bag came too."));
    else
    {
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        Trip->Say(TEXT("No clear return pad. Walk paused for a level check."),120.);
    }
}

void AFS01Visitor::Use(int32 Index)
{
    FFS01Trip& T=*Trip;
    if (!T.Stops.IsValidIndex(Index) || !GetCharacterMovement()->IsMovingOnGround()) return;
    const FFS01Stop& S=T.Stops[Index];
    const bool bMarked=T.Goal==S.Id;
    if (S.Kind==TEXT("wood"))
    {
        if (T.Logs>=3) {T.Say(TEXT("Bag full. Take your logs to the sawmill."));return;}
        if (T.Seconds<T.NextCut) {T.Say(TEXT("Give the woodpile a moment."));return;}
        ++T.Logs;
        T.NextCut=T.Seconds+3.;
        T.Say(TEXT("Log collected. Follow the sandy path east to the waterwheel."));
    }
    else if (S.Kind==TEXT("saw"))
    {
        if (T.Logs<1 || T.Timber>=6) {T.Say(TEXT("Bring a log from camp and leave space for timber."));return;}
        --T.Logs;
        ++T.Timber;
        T.Say(TEXT("Timber ready. Take the free ferry to Bellford."));
    }
    else if (S.Kind==TEXT("ferry"))
    {
        if (!Land(S.Landing,S.Heading)) {T.Say(TEXT("The landing is blocked. You are still on this quay."));return;}
        T.Say(S.Id==TEXT("ToBellford")?TEXT("Welcome to Bellford. Thread & Timber is in the Quayside Exchange."):
              TEXT("Back at Mill Island wharf."));
    }
    else if (S.Kind==TEXT("lift"))
    {
        const bool Down=S.Id.EndsWith(TEXT("Down"));
        if ((Down && !T.Below.IsEmpty()) || (!Down && T.Below!=S.Data)) return;
        if (!Land(S.Landing,S.Heading,Down?S.Data:FString()))
        {
            T.Say(TEXT("Lift held. The other landing is blocked."));
            return;
        }
        T.Say(Down?TEXT("Two floors. Follow the side ramp down, then the green signs back up."):
                   TEXT("Back on the streets of Calderwick."),6.);
        if (Down) T.Goal=S.Data+TEXT("Up");
        else T.Goal=S.Data+TEXT("Down");
        return;
    }
    else if (S.Kind==TEXT("gate"))
    {
        T.Say(TEXT("Airport reserved for future journeys. No flights today."));
        return;
    }
    else if (S.Kind==TEXT("stamp"))
    {
        const bool bNew=!T.Stamps.Contains(S.Data);
        if (bNew) {T.Stamps.Add(S.Data);T.Coins+=25;}
        T.Say(FString::Printf(TEXT("%s  /  %d of 4 districts"),bNew?TEXT("New stamp!  +25 coins"):TEXT("Already stamped"),T.Stamps.Num()));
    }
    else if (S.Kind==TEXT("camp"))
    {
        Recover();
        return;
    }
    else if (S.Id==TEXT("D14") || S.Id==TEXT("D15"))
    {
        if (T.Timber<=0) {T.Say(TEXT("One cut timber needed. The sawmill is on Mill Island."));return;}
        --T.Timber;
        const int32 Pay=S.Id==TEXT("D14")?8:4;
        T.Coins+=Pay;
        T.Say(FString::Printf(TEXT("Timber delivered.  +%d coins"),Pay));
    }
    else if (S.Id==TEXT("D60"))
    {
        T.bStampsDone=T.Stamps.Num()==4;
        T.Say(T.bStampsDone?TEXT("Four Shores postcard collected. Take it to the departure window."):
              TEXT("Visit the four marked stamp counters, then return here."));
    }
    else if (const auto* Room=T.Rooms.Find(S.Id))
    {
        if (Room->Price==0)
        {
            T.Say(Room->Name+TEXT("   ")+Room->Hours+TEXT("   /   ")+Room->Activity,6.);
            return;
        }
        if (!T.Purchases.Contains(S.Id))
        {
            if (T.Coins<Room->Price) {T.Say(TEXT("Collect district stamps or sell timber for more coins."));return;}
            T.Coins-=Room->Price;
            T.Purchases.Add(S.Id);
        }
        if (Room->Item.Contains(TEXT("cap"))) T.Cap=Room->Item;
        if (S.Id==TEXT("D02") || S.Id==TEXT("D07")) T.Shoes=Room->Item;
        if (S.Id==TEXT("D13")) T.Say(TEXT("Scooter unlocked. Use V outdoors for trial speed."));
        else T.Say(Room->Item+TEXT(" is in your bag."));
    }
    if (bMarked) T.Advance();
}
void AFS01Visitor::Tour(APlayerController& PC,int32 Index)
{
    FFS01Trip& T=*Trip;
    T.bMap=false;
    T.bQuiet=false;
    T.At=INDEX_NONE;
    if (!T.Cameras.IsValidIndex(Index) || !T.Cameras[Index].IsValid())
    {
        T.View=INDEX_NONE;
        PC.SetViewTarget(this);
        T.NextDetail=0.;
        return;
    }
    if (T.View==INDEX_NONE && !GetCharacterMovement()->IsMovingOnGround()) return;
    GetCharacterMovement()->StopMovementImmediately();
    T.View=Index;
    PC.SetViewTarget(T.Cameras[Index].Get());
    T.NextDetail=0.;
}

void AFS01Visitor::Walk(APlayerController& PC,float Dt)
{
    auto& T=*Trip;
    auto Held=[&PC](FKey K){return PC.IsInputKeyDown(K);};
    auto Pressed=[&PC](FKey K){return PC.WasInputKeyJustPressed(K);};
    auto Stick=[&PC](FKey K)
    {
        const float V=PC.GetInputAnalogKeyState(K);
        return FMath::Sign(V)*FMath::Clamp((FMath::Abs(V)-.18f)/.82f,0.f,1.f);
    };
    if (Pressed(EKeys::N) || Pressed(EKeys::Gamepad_DPad_Down)) T.bEve=!T.bEve;
    if (Pressed(EKeys::H)) T.bQuiet=!T.bQuiet;
    if (Pressed(EKeys::G) || Pressed(EKeys::Gamepad_DPad_Up))
        Tour(PC,T.View==INDEX_NONE?T.Aerial:INDEX_NONE);
    if (T.View!=INDEX_NONE)
    {
        const int32 Total=T.Cameras.Num();
        if (Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Right)) Tour(PC,(T.View+1)%Total);
        else if (Pressed(EKeys::Left) || Pressed(EKeys::Gamepad_DPad_Left)) Tour(PC,(T.View+Total-1)%Total);
        else if (Pressed(EKeys::BackSpace) || Pressed(EKeys::Gamepad_FaceButton_Right)) Tour(PC,INDEX_NONE);
        return;
    }
    if (Pressed(EKeys::M) || Pressed(EKeys::Gamepad_Special_Left))
    {
        T.bMap=!T.bMap;
        T.bQuiet=false;
        T.Page=FMath::Max(0,T.Book.IndexOfByKey(T.Goal));
    }
    if (T.bMap)
    {
        const int32 N=T.Book.Num();
        if (Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Right)) T.Page=(T.Page+1)%N;
        if (Pressed(EKeys::Left) || Pressed(EKeys::Gamepad_DPad_Left)) T.Page=(T.Page+N-1)%N;
        if (Pressed(EKeys::PageDown) || Pressed(EKeys::Gamepad_RightShoulder)) T.Page=(T.Page+8)%N;
        if (Pressed(EKeys::PageUp) || Pressed(EKeys::Gamepad_LeftShoulder)) T.Page=(T.Page+N-8)%N;
        if (Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom))
        {
            T.Goal=T.Book[T.Page];
            T.bMap=false;
            T.Say(TEXT("Marked  /  ")+T.Destination());
        }
        if (Pressed(EKeys::BackSpace) || Pressed(EKeys::Gamepad_FaceButton_Right)) T.bMap=false;
        return;
    }
    if (Pressed(EKeys::Home)) {Recover();return;}
    if (Pressed(EKeys::V) || Pressed(EKeys::Gamepad_FaceButton_Top))
    {
        if (!T.Below.IsEmpty()) T.Say(TEXT("Walk inside Calderwick labs."));
        else if (!T.Purchases.Contains(TEXT("D13"))) T.Say(TEXT("Visit Volt Yard at Quayside for a scooter."));
        else if (GetCharacterMovement()->IsMovingOnGround())
        {
            T.bBike=!T.bBike;
            T.Say(T.bBike?TEXT("Scooter speed on. Use V to walk."):TEXT("On foot."));
        }
    }
    float DX=0,DY=0;
    PC.GetInputMouseDelta(DX,DY);
    FRotator Look=PC.GetControlRotation();
    Look.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch)+double(-DY*.145f+Stick(EKeys::Gamepad_RightY)*Dt*82.f),-81.,81.);
    Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+DX*.145f+Stick(EKeys::Gamepad_RightX)*Dt*139.f);
    Look.Roll=0.;
    PC.SetControlRotation(Look);
    const bool Run=Held(EKeys::LeftShift) || Held(EKeys::Gamepad_LeftThumbstick);
    const float OnFoot=Run?(T.Shoes.IsEmpty()?910.f:1010.f):520.f;
    GetCharacterMovement()->MaxWalkSpeed=T.bBike?1680.f:OnFoot;
    const double Fwd=double(Held(EKeys::W))-double(Held(EKeys::S))+Stick(EKeys::Gamepad_LeftY);
    const double Side=double(Held(EKeys::D))-double(Held(EKeys::A))+Stick(EKeys::Gamepad_LeftX);
    const FVector Intent=FVector(Fwd,Side,0).GetClampedToMaxSize(1.);
    const FVector Facing=FRotator(0.,Look.Yaw,0.).RotateVector(Intent);
    AddMovementInput(Facing.GetSafeNormal(),float(Intent.Size()));
    if (Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom)) Jump();
    if (!Held(EKeys::SpaceBar) && !Held(EKeys::Gamepad_FaceButton_Bottom)) StopJumping();
    T.At=T.Nearby(*this);
    if (Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Left)) Use(T.At);
}

void AFS01Visitor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Trip || !Trip->bLoaded) return;
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    FFS01Trip& T=*Trip;
    const FVector Here=GetActorLocation();
    if ((Here.Z<(T.Below.IsEmpty()?80.:-4140.) || FMath::Abs(Here.X)>105000. || FMath::Abs(Here.Y)>133000.) &&
        GetCharacterMovement()->MovementMode!=MOVE_None)
    {
        Tour(*PC,INDEX_NONE);
        Recover();
    }
    Walk(*PC,DeltaSeconds);
    FVector At=GetActorLocation(), Speed=GetVelocity();
    if (T.Cameras.IsValidIndex(T.View) && T.Cameras[T.View].IsValid())
    {
        At=T.Cameras[T.View]->GetActorLocation();
        Speed=FVector::ZeroVector;
    }
    T.Update(*GetWorld(),At,Speed,DeltaSeconds);
}
