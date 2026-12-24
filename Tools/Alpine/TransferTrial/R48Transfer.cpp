#include "R48Transfer.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/GameViewportClient.h"

#include "R48LinkState.h"
#include "R48Coil.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogR48Link,Log,All);

namespace R48Transfer
{
static bool Hex(const FString& S,int32 Length)
{
    if (S.Len()!=Length) return false;
    for (int32 I=0; I<Length; ++I)
    {
        const TCHAR C=S[I];
        if (!((C>='0' && C<='9') || (C>='a' && C<='f'))) return false;
    }
    return true;
}

static bool LiftLocations(UWorld* W,TArray<FVector>& Positions)
{
    const FName Tags[]={TEXT("EBM_ALPINE_VILLAGE_LIFT_BASE"),TEXT("EBM_ALPINE_VILLAGE_LIFT_SUMMIT"),
        TEXT("EBM_EXTRA_LIFT_BASE_MEADOW"),TEXT("EBM_EXTRA_LIFT_SUMMIT_MEADOW"),
        TEXT("EBM_EXTRA_LIFT_BASE_PARK"),TEXT("EBM_EXTRA_LIFT_SUMMIT_PARK")};
    Positions.SetNum(6);
    bool Seen[6]{};
    int32 Found=0;
    for (TActorIterator<AActor> It(W);It;++It)
    {
        for (int32 K=0;K<6;++K)
        {
            if (!It->ActorHasTag(Tags[K])) continue;
            if (Seen[K]) return false;
            Positions[K]=It->GetActorLocation();
            if (Positions[K].ContainsNaN()) return false;
            Seen[K]=true;
            ++Found;
        }
    }
    return Found==6;
}


static bool standing(ACharacter* Hero)
{
    if(!Hero || !Hero->GetActorEnableCollision() || !Hero->IsActorTickEnabled() ||
       Hero->GetAttachParentActor() || !Hero->GetCapsuleComponent() ||
       !Hero->GetCapsuleComponent()->IsQueryCollisionEnabled())return false;
    const auto* Controller=Cast<APlayerController>(Hero->GetController());
    const auto* Motion=Hero->GetCharacterMovement();
    return Controller && Controller->GetPawn()==Hero && Controller->GetViewTarget()==Hero &&
        Motion && Motion->MovementMode==MOVE_Walking && Motion->CurrentFloor.IsWalkableFloor() &&
        !Motion->CurrentFloor.HitResult.bStartPenetrating && FR48CoilSeat::Ready(*Hero);
}

static Point foot(ACharacter* Hero)
{
    const auto P=Hero->GetActorLocation();
    return {P.X,P.Y,P.Z-R48Walk::Stand};
}

static const TCHAR* label(Gate Place)
{
    return Place==Gate::Hire?TEXT("hire"):Place==Gate::Outside?TEXT("outside"):TEXT("none");
}
}

struct FR48TransferRuntime
{
    R48Transfer::Session Trip;
    R48Transfer::Landing Arrival;
    R48Transfer::Route Walk;
    TArray<FVector> Lifts;
    FString Village;
    bool bQA=false,bDirect=false,bShowcase=false;
    bool bHeroSnapshot=false,bAxe=false,bGuide=true;
    int32 HeroMoney=0,HeroBands=100,HeroLoot=0,HeroBundles=0,HeroPalette=-1;
    float HeroSpecial=100.f;
    TArray<int64> HeroXP; TMap<FString,int32> HeroInventory; EBMAdventure::Journal HeroJournal;

    bool Read(UWorld* World)
    {
        const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("RailTrial/R48Transfer.path"));
        TArray<FString> Lines;
        const int64 Size=IFileManager::Get().FileSize(*File);
        if(Size<80 || Size>96000 || !FFileHelper::LoadFileToStringArray(Lines,*File) ||
           Lines.Num()<12 || Lines.Num()>R48Walk::Limit+7)return false;
        TArray<FString> Header;
        Lines[0].ParseIntoArrayWS(Header);
        if(Header.Num()!=4 || Header[0]!=TEXT("R48C1") ||
           !FPackageName::IsValidLongPackageName(Header[1]) ||
           !Header[1].StartsWith(TEXT("/Game/Maps/")) || !Header[1].Contains(TEXT("/AlpineSkiTrade")) ||
           Header[1]!=World->GetPackage()->GetName() || !R48Transfer::Hex(Header[2],64) ||
           !R48Transfer::Hex(Header[3],32) || !R48Transfer::LiftLocations(World,Lifts))return false;
        Village=Header[1];
        for(int32 I=1;I<Lines.Num();++I)
        {
            TArray<FString> Values;
            Lines[I].ParseIntoArrayWS(Values);
            if(Values.Num()!=3 || !Values[0].IsNumeric() || !Values[1].IsNumeric() ||
               !Values[2].IsNumeric())return false;
            const R48Walk::Point P{FCString::Atod(*Values[0]),FCString::Atod(*Values[1]),
                                   FCString::Atod(*Values[2])};
            if(I<=6)
            {
                if(!R48Walk::Guide::finite(P) || !Lifts[I-1].Equals(FVector(P.X,P.Y,P.Z),.015))
                    return false;
            }
            else if(!Walk.add(P))return false;
        }
        return Walk.begin();
    }

    bool Stable(UWorld* World) const
    {
        TArray<FVector> Current;
        if(World->GetPackage()->GetName()!=Village || !R48Transfer::LiftLocations(World,Current))return false;
        for(int32 I=0;I<6;++I)if(!Current[I].Equals(Lifts[I],.015))return false;
        return true;
    }
};

UR48TransferInstance* UR48TransferInstance::Active(UWorld* World)
{
    if(!World || World->WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone ||
       IsRunningCommandlet() || !FParse::Param(FCommandLine::Get(),TEXT("EBMRailBench")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMRailConnect")))return nullptr;
    return Cast<UR48TransferInstance>(World->GetGameInstance());
}

bool UR48TransferInstance::ReadyToReturn(ACharacter* Hero)
{
    return R48Transfer::standing(Hero);
}

bool UR48TransferInstance::Arrive(int32& Pounds)
{
    if(!Transit || GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
       !Transit->Trip.arrive(Pounds))return false;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK ARRIVE stop=0 money=%d"),Pounds);
    return true;
}

bool UR48TransferInstance::AtRail()const
{
    return Transit && Transit->Trip.Stage==R48Transfer::Phase::Platform;
}

bool UR48TransferInstance::InTransit()const
{
    return Transit && (Transit->Trip.Stage==R48Transfer::Phase::ToRail ||
                       Transit->Trip.Stage==R48Transfer::Phase::ToVillage);
}

bool UR48TransferInstance::Return(int32 Platform,bool bRiding,ACharacter* Hero,int32 Pounds)
{
    if(!AtRail() || GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
       !Transit->Trip.back(Platform,bRiding,R48Transfer::standing(Hero),Pounds))return false;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK BACK gate=%s money=%d"),
           R48Transfer::label(Transit->Trip.From),Pounds);
    UGameplayStatics::OpenLevel(GetWorld(),FName(*Transit->Village),true,
        Transit->bShowcase?TEXT("game=/Script/ElasticBandManV2.R48ShowcaseMode"):TEXT("game=/Script/ElasticBandManV2.R48TransferMode"));
    return true;
}

AR48TransferMode::AR48TransferMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    PlayerControllerClass=AR48TransferController::StaticClass();
    HUDClass=AR48TransferHUD::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
}

void AR48TransferMode::RestartPlayer(AController*) {}

void AR48TransferMode::StartPlay()
{
    Super::StartPlay();
    Start=FPlatformTime::Seconds();
    auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!Link)return Stop(TEXT("inactive"));
    if(!Link->Transit)
    {
        Link->Transit=MakeShared<FR48TransferRuntime>();
        const TCHAR* Cmd=FCommandLine::Get();
        Link->Transit->bQA=FParse::Param(Cmd,TEXT("EBMRailSmoke")) &&
            FParse::Param(Cmd,TEXT("EBMRailExit")) && FParse::Param(Cmd,TEXT("unattended"));
        Link->Transit->bDirect=FParse::Param(Cmd,TEXT("EBMRailDirect"));
    }
    bReturning=Link->Transit->Trip.Stage==R48Transfer::Phase::ToVillage;
    if(!bReturning && Link->Transit->Trip.Stage!=R48Transfer::Phase::New)return Stop(TEXT("bad_entry"));
    SetActorTickEnabled(true);
}

void AR48TransferMode::Stop(const TCHAR* Reason)
{
    bDone=true;
    if(Reason)
    {
        UE_LOG(LogR48Link,Error,TEXT("EBM_R48_FAIL connection reason=%s"),Reason);
    }
    const TCHAR* Cmd=FCommandLine::Get();
    if(UR48TransferInstance::Active(GetWorld()) && FParse::Param(Cmd,TEXT("EBMRailExit")) &&
       FParse::Param(Cmd,TEXT("EBMRailSmoke")) && FParse::Param(Cmd,TEXT("unattended")))
        FPlatformMisc::RequestExit(false);
}

void AR48TransferMode::UseTransfer()
{
    using namespace R48Transfer;
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* Hero=Walker.Get();
    if(!Link || !Link->Transit || bDone || !bGrounded || !standing(Hero))return;
    auto& R=*Link->Transit;
    const auto Place=location(R.Walk,foot(Hero));
    if(Place==Gate::Neither)return;
    if(!R.Stable(GetWorld()))return Stop(TEXT("changed_lifts"));
    if(!R.Trip.transfer(Place,true))return;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK DEPART gate=%s money=%d"),
           label(Place),R.Trip.Wallet);
    bDone=true;
    UGameplayStatics::OpenLevel(GetWorld(),FName(TEXT("/Engine/Maps/Entry")),true,
        TEXT("game=/Script/ElasticBandManV2.EBMGornergratMode"));
}

void AR48TransferMode::Tick(float DeltaSeconds)
{
    using namespace R48Transfer;
    Super::Tick(DeltaSeconds);
    if(bDone)return;
    const double Age=FPlatformTime::Seconds()-Start;
    if(!bPossessed && Age>Landing::StartupLimit)return Stop(TEXT("startup_timeout"));
    if(++Frames<25 || Age<2.)return;
    UWorld* World=GetWorld();
    auto* Link=UR48TransferInstance::Active(World);
    if(!Link || !Link->Transit || !World->GetPhysicsScene() || World->GetAuthGameMode()!=this)
        return Stop(TEXT("inactive_world"));
    auto& R=*Link->Transit;
    if(R.bQA && Age>550.)return Stop(TEXT("timeout"));
    APlayerController* PC=World->GetFirstPlayerController();
    if(!PC)return Stop(TEXT("controller"));
    auto& Q=R.Walk;
    const bool bOutside=bReturning && R.Trip.From==Gate::Outside;
    if(!bPossessed)
    {
        if((!Q.Ready && !R.Read(World)) || !R.Stable(World) || PC->GetPawn())
            return Stop(TEXT("route_or_pawn"));
        const int I=bOutside?Q.Count-1:0;
        const auto& Spawn=Q.Path[I];
        const auto& Toward=Q.Path[bOutside?I-1:1];
        const auto Yaw=FVector(Toward.X-Spawn.X,Toward.Y-Spawn.Y,0.).Rotation();
        const FVector Origin(Spawn.X,Spawn.Y,Spawn.Z+R48Walk::Stand);
        FActorSpawnParameters Settings;
        Settings.ObjectFlags|=RF_Transient;
        Settings.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        auto* Pawn=World->SpawnActor<AEBMCharacter>(AEBMCharacter::StaticClass(),Origin,Yaw,Settings);
        if(!Pawn || !Pawn->GetActorLocation().Equals(Origin,.1))return Stop(TEXT("landing_blocked"));
        PC->Possess(Pawn);
        PC->SetControlRotation(FRotator(-14.,Yaw.Yaw,0.));
        if(PC->GetPawn()!=Pawn || !Pawn->GetCapsuleComponent() ||
           !FMath::IsNearlyEqual(Pawn->GetCapsuleComponent()->GetScaledCapsuleRadius(),38.f) ||
           !FMath::IsNearlyEqual(Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),90.f))
            return Stop(TEXT("unexpected_character"));
        const double Spawned=FPlatformTime::Seconds();
        if(Spawned-Start>Landing::StartupLimit)return Stop(TEXT("spawn_timeout"));
        Walker=Pawn;
        bPossessed=true;
        R.Arrival.begin(Spawned);
        UE_LOG(LogR48Link,Display,TEXT("EBM_R48_POSSESSED gate=%s startup=%.2f frame=%d"),
               label(bOutside?Gate::Outside:Gate::Hire),Spawned-Start,Frames);
        return;
    }
    auto* Hero=Walker.Get();
    if(!Hero || PC->GetPawn()!=Hero || PC->IsMoveInputIgnored())return Stop(TEXT("lost_player"));
    const Point Here=foot(Hero);
    const bool Solid=standing(Hero);
    if(!bGrounded)
    {
        const Gate Required=bOutside?Gate::Outside:Gate::Hire;
        const double Now=FPlatformTime::Seconds();
        const Gate Actual=location(Q,Here);
        const double Speed=Hero->GetVelocity().Size2D();
        const auto Result=R.Arrival.sample(Now,DeltaSeconds,Solid,Speed,Actual==Required);
        if(R.Arrival.Samples==1 || Result!=Support::Waiting)
        {
            const auto* Motion=Hero->GetCharacterMovement();
            const auto* Body=Hero->GetCapsuleComponent();
            UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LANDING gate=%s actual=%s age=%.2f wall=%.2f active=%.2f samples=%d stable=%d solid=%d speed=%.2f feet=%.2f,%.2f,%.2f mode=%d floor=%d penetration=%d view=%d collision=%d tick=%d attached=%d coil=%d"),
                label(Required),label(Actual),Now-Start,Now-R.Arrival.Began,R.Arrival.Active,
                R.Arrival.Samples,R.Arrival.Settled,Solid?1:0,Speed,Here.X,Here.Y,Here.Z,
                Motion?static_cast<int32>(Motion->MovementMode):-1,
                Motion && Motion->CurrentFloor.IsWalkableFloor()?1:0,
                Motion && Motion->CurrentFloor.HitResult.bStartPenetrating?1:0,
                PC->GetViewTarget()==Hero?1:0,
                Hero->GetActorEnableCollision() && Body && Body->IsQueryCollisionEnabled()?1:0,
                Hero->IsActorTickEnabled()?1:0,Hero->GetAttachParentActor()?1:0,
                FR48CoilSeat::Ready(*Hero)?1:0);
        }
        if(Result==Support::Failed)return Stop(TEXT("unsupported_landing"));
        if(Result!=Support::Grounded)return;
        if(!R.Trip.land(Required,true))return Stop(TEXT("unexpected_gate"));
        bGrounded=true;
        UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK LAND gate=%s returns=%d money=%d grounded=1"),
               label(Required),R.Trip.Returns,R.Trip.Wallet);
        if(!R.bQA)Q.Sign=bOutside?-1:1;
        if(bOutside && R.bQA)Q.Last=Here;
    }
    if(!R.bQA)
    {
        // Preview-only, non-colliding route markings on the measured walk.
        // No edits to the persistent terrain or map, and no guide in QA runs.
        const auto Marker=[](const Point& P){return FVector(P.X,P.Y,P.Z+12.);};
        const FVector Player=Hero->GetActorLocation();
        for(int I=1; I<Q.Count; ++I)
        {
            const FVector A=Marker(Q.Path[I-1]),B=Marker(Q.Path[I]);
            if(FVector::DistSquared2D(Player,A)>10000.*10000.)continue;
            DrawDebugLine(World,A,B,FColor(25,235,197),false,0.f,0,9.f);
            if(I%8==0)
            {
                const FVector D=(B-A).GetSafeNormal2D()*static_cast<double>(Q.Sign);
                const FVector Arrow=B+FVector(0,0,16);
                DrawDebugDirectionalArrow(World,Arrow-D*50.,Arrow+D*60.,30.f,FColor(255,191,35),false,0.f,0,7.f);
            }
        }
        for(const int Index:{0,Q.Count-1})
        {
            const FVector Gate=Marker(Q.Path[Index]);
            if(FVector::DistSquared2D(Player,Gate)>10000.*10000.)continue;
            DrawDebugLine(World,Gate,Gate+FVector(0,0,200),FColor(255,191,35),false,0.f,0,12.f);
        }
        return;
    }
    if(!Solid)return Stop(TEXT("support_lost"));
    if(R.bDirect)
    {
        if(!bReturning){UseTransfer();return;}
    }
    else
    {
        R48Walk::Input Drive;
        using Step=R48Walk::Result;
        const R48Walk::State Current{Here,Hero->GetVelocity().Size2D(),Solid};
        switch(Q.advance(Current,DeltaSeconds,Drive))
        {
            case Step::Settling:
            case Step::Pause:
            case Step::Start:return;
            case Step::Steer:
            {
                const FVector Motion(Drive.X,Drive.Y,0.);
                PC->SetControlRotation(FRotator(-14.,Motion.Rotation().Yaw,0.));
                Hero->AddMovementInput(Motion.GetSafeNormal(),static_cast<float>(Motion.Size()));
                return;
            }
            case Step::Return:
                if(bReturning || location(Q,Here)!=Gate::Outside)return Stop(TEXT("invalid_turn"));
                UseTransfer();
                return;
            case Step::Done:break;
            default:
                UE_LOG(LogR48Link,Error,TEXT("EBM_R48_FAIL connection walk index=%d sign=%d"),Q.Target,Q.Sign);
                return Stop(TEXT("movement"));
        }
    }
    if(!bReturning || R.Trip.Returns!=1 || R.Trip.Wallet!=8 || location(Q,Here)!=Gate::Hire ||
       !R.Stable(World) || (!R.bDirect && !Q.Finished))return Stop(TEXT("return_state"));
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK COMPLETE gate=%s returns=1 money=8 home=1 walked_cm=%.2f"),
           label(R.Trip.From),Q.Covered);
    Stop(nullptr);
}

void AR48TransferController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor=true;
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    if(auto* Viewport=GetWorld()->GetGameViewport())
        Viewport->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
}

void AR48TransferController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if(!InputComponent)return;
    for(const FKey& Key : {EKeys::MouseX,EKeys::MouseY,EKeys::MouseWheelAxis,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})
        InputComponent->BindAxisKey(Key).bConsumeInput=false;
}

void AR48TransferController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* PlayerCharacter=Cast<ACharacter>(GetPawn());
    auto* VillageMode=GetWorld()->GetAuthGameMode<AR48TransferMode>();
    if(!PlayerCharacter || !Link || !Link->Transit || !VillageMode || Link->Transit->bQA ||
       Link->Transit->Trip.Stage!=R48Transfer::Phase::Village || !IsLocalController() ||
       UGameplayStatics::IsGamePaused(this))return;
    if(WasInputKeyJustPressed(EKeys::T) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        VillageMode->UseTransfer();
        return;
    }
    if(WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
        Link->Transit->Walk.Sign*=-1;

    float DX=0.f,DY=0.f;
    const bool bDrag=IsInputKeyDown(EKeys::LeftMouseButton)||IsInputKeyDown(EKeys::RightMouseButton)||IsInputKeyDown(EKeys::MiddleMouseButton);
    float OrbitX=0.f,OrbitY=0.f;
    const bool bPosition=GetMousePosition(OrbitX,OrbitY);
    const FVector2D OrbitNow(OrbitX,OrbitY);
    if(bDrag)
    {
        float ScaledX=0.f,ScaledY=0.f;
        GetInputMouseDelta(ScaledX,ScaledY);
        // GetInputMouseDelta is processed by UE's default 0.07 sensitivity.
        // Use raw movement in pixels; if unavailable, undo only that axis gain.
        if(PlayerInput)
        {
            DX=PlayerInput->GetRawKeyValue(EKeys::MouseX);
            DY=PlayerInput->GetRawKeyValue(EKeys::MouseY);
            if(FMath::IsNearlyZero(DX) && !FMath::IsNearlyZero(ScaledX)) DX=ScaledX/FMath::Max(FMath::Abs(PlayerInput->GetMouseSensitivityX()),.01f);
            if(FMath::IsNearlyZero(DY) && !FMath::IsNearlyZero(ScaledY)) DY=ScaledY/FMath::Max(FMath::Abs(PlayerInput->GetMouseSensitivityY()),.01f);
        }
        if((FMath::IsNearlyZero(DX)&&FMath::IsNearlyZero(DY)) && bOrbitHeld && bPosition && bOrbitPointer)
        {
            const FVector2D Diff=OrbitNow-OrbitPrev;
            if(Diff.SizeSquared()<=22500.){DX=static_cast<float>(Diff.X);DY=static_cast<float>(Diff.Y);}
        }
        // Reverse mouse drag only: keyboard and gamepad look remain unchanged.
        DX=-FMath::Clamp(DX,-240.f,240.f);DY=-FMath::Clamp(DY,-240.f,240.f);
        if(!bOrbitReported && (!FMath::IsNearlyZero(DX)||!FMath::IsNearlyZero(DY)))
        {
            UE_LOG(LogTemp,Display,TEXT("EBM_R48_MOUSE_ORBIT_V3 mode=R48Transfer left=%d dx=%.2f dy=%.2f scaledx=%.2f scaledy=%.2f"),IsInputKeyDown(EKeys::LeftMouseButton)?1:0,DX,DY,ScaledX,ScaledY);
            bOrbitReported=true;
        }
    }
    if(!bDrag)bOrbitReported=false;
    bOrbitHeld=bDrag;
    bOrbitPointer=bPosition;
    OrbitPrev=OrbitNow;
    DX+=static_cast<float>((IsInputKeyDown(EKeys::Right)?1.f:0.f)-(IsInputKeyDown(EKeys::Left)?1.f:0.f))*520.f*DeltaTime;
    DY+=static_cast<float>((IsInputKeyDown(EKeys::Down)?1.f:0.f)-(IsInputKeyDown(EKeys::Up)?1.f:0.f))*400.f*DeltaTime;
    FRotator View=GetControlRotation();
    View.Yaw+=DX*.35+120.*GetInputAnalogKeyState(EKeys::Gamepad_RightX)*DeltaTime;
    View.Pitch=FMath::Clamp(FRotator::NormalizeAxis(View.Pitch)-DY*.35+
        95.*GetInputAnalogKeyState(EKeys::Gamepad_RightY)*DeltaTime,-75.,60.);
    SetControlRotation(View);
    if(auto* Boom=PlayerCharacter->FindComponentByClass<USpringArmComponent>())
    {
        const float Scroll=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if(!FMath::IsNearlyZero(Scroll))
            Boom->TargetArmLength=FMath::Clamp(Boom->TargetArmLength-Scroll*50.f,100.f,850.f);
    }
    const FRotator Flat(0.,View.Yaw,0.);
    const float Along=(IsInputKeyDown(EKeys::W)?1.f:0.f)-(IsInputKeyDown(EKeys::S)?1.f:0.f)
                      +GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const float Across=(IsInputKeyDown(EKeys::D)?1.f:0.f)-(IsInputKeyDown(EKeys::A)?1.f:0.f)
                       +GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    PlayerCharacter->AddMovementInput(Flat.Vector(),Along);
    PlayerCharacter->AddMovementInput(Flat.RotateVector(FVector::RightVector),Across);
    if(WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
        PlayerCharacter->Jump();
    if(WasInputKeyJustReleased(EKeys::SpaceBar) || WasInputKeyJustReleased(EKeys::Gamepad_FaceButton_Bottom))
        PlayerCharacter->StopJumping();
}

void AR48TransferHUD::DrawHUD()
{
    using namespace R48Transfer;
    Super::DrawHUD();
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* PC=GetOwningPlayerController();
    auto* Hero=Cast<ACharacter>(GetOwningPawn());
    if(!Link || !Link->Transit || !PC || !Canvas || !GEngine || !Hero ||
       Link->Transit->Trip.Stage!=Phase::Village)return;
    auto* Typeface=GEngine->GetMediumFont();
    if(!Typeface)return;
    const auto& Data=*Link->Transit;
    const Point Here=foot(Hero);
    const auto Which=standing(Hero)?location(Data.Walk,Here):Gate::Neither;
    const Arrow Cue=next(Data.Walk,Here);
    const bool bUphill=Data.Walk.Sign>0;
    const float U=FMath::Clamp(FMath::Min(Canvas->ClipX/825.f,Canvas->ClipY/555.f),.58f,1.45f);
    const float X=20.f*U,Y=20.f*U;
    const FLinearColor Ink(.005f,.017f,.028f,.94f),White(.93f,.97f,.96f),Teal(.17f,.83f,.72f);
    const FLinearColor Gold(1.f,.58f,.085f);
    const auto TextAt=[&](const FString& Value,float Left,float Top,float Height,float Wide,FLinearColor Colour)
    {
        float TW=0.f,TH=0.f;
        GetTextSize(Value,TW,TH,Typeface,1.f);
        const float Size=U*FMath::Min(Height/FMath::Max(TH,1.f),Wide/FMath::Max(TW,1.f));
        DrawText(Value,Colour,X+Left*U,Y+Top*U,Typeface,Size,false);
    };
    DrawRect(Ink,X,Y,356.f*U,131.f*U);
    DrawRect(Teal,X,Y,4.f*U,131.f*U);
    TextAt(TEXT("HIGH RIDGE    /    R48    /    TRANSFER"),16,11,15,323,Teal);
    const FString DestinationLabel=bUphill?TEXT("Railway transfer"):TEXT("Ski hire");
    TextAt(FString::Printf(TEXT("%s    %.0f m"),*DestinationLabel,Cue.Remaining*.01),16,32,25,308,White);
    const FString Route=Cue.OffRoute>180.?FString::Printf(TEXT("%.0f m back to marked path"),Cue.OffRoute*.01):
        TEXT("Steep walk   /   R or D-pad up to reverse");
    TextAt(Route,16,64,15,321,White);
    if(Which!=Gate::Neither)
    {
        DrawRect(Gold,X+14.f*U,Y+89.f*U,327.f*U,31.f*U);
        const FString Prompt=Which==Gate::Hire?TEXT("T / B   Direct transfer to Zermatt GGB"):
                                               TEXT("T / B   Transfer to Zermatt GGB");
        TextAt(Prompt,22,95,17,311,Ink);
    }
    else
    {
        TextAt(TEXT("Direct transfer available at ski hire"),16,96,16,320,Gold);
    }
    const FVector Ahead(Cue.Aim.X-Here.X,Cue.Aim.Y-Here.Y,0.);
    if(Ahead.Size2D()<8.)return;
    const double Angle=FMath::DegreesToRadians(Ahead.Rotation().Yaw-PC->GetControlRotation().Yaw);
    const float CX=X+178.f*U,CY=Y+163.f*U;
    DrawRect(Ink,X+148.f*U,Y+133.f*U,60.f*U,60.f*U);
    const float DX=static_cast<float>(FMath::Sin(Angle)),DY=-static_cast<float>(FMath::Cos(Angle));
    const auto Chevron=[&](float Width,FLinearColor Tint)
    {
        for(const float Flip:{1.f,-1.f})
            DrawLine(CX+DX*15.f*U,CY+DY*15.f*U,
                CX+(-DX*8.f+Flip*DY*14.f)*U,CY+(-DY*8.f-Flip*DX*14.f)*U,Tint,Width*U);
    };
    Chevron(8.f,Ink);
    Chevron(4.f,Gold);
}

AR48ShowcaseMode::AR48ShowcaseMode()
{
    PlayerControllerClass=AR48ShowcaseController::StaticClass();
    HUDClass=AR48ShowcaseHUD::StaticClass();
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}

void AR48ShowcaseMode::StartPlay()
{
    Super::StartPlay();
    auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!Link || !FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase"))){bFailed=true;return;}
    if(!Link->Transit){Link->Transit=MakeShared<FR48TransferRuntime>();Link->Transit->bShowcase=true;}
    auto& R=*Link->Transit;
    bReturning=R.Trip.Stage==R48Transfer::Phase::ToVillage;
    if(!R.bShowcase || (!bReturning && R.Trip.Stage!=R48Transfer::Phase::New) ||
       (!R.Walk.Ready&&!R.Read(GetWorld())) || !R.Stable(GetWorld()))
    {bFailed=true;UE_LOG(LogR48Link,Error,TEXT("EBM_SHOWCASE route unavailable; normal gameplay retained"));}
}

void AR48ShowcaseMode::Tick(float DeltaSeconds)
{
    using namespace R48Transfer;
    Super::Tick(DeltaSeconds);
    if(bFailed)return;
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Hero=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    if(!Link||!Link->Transit||!Hero)return;
    auto& R=*Link->Transit;
    if(!bPlaced)
    {
        const int I=bReturning&&R.Trip.From==Gate::Outside?R.Walk.Count-1:0;
        const auto P=R.Walk.Path[I],N=R.Walk.Path[I?I-1:1];
        const FRotator Facing=FVector(N.X-P.X,N.Y-P.Y,0.).Rotation();
        const FVector Target(P.X,P.Y,P.Z+R48Walk::Stand);
        if(!Hero->TeleportTo(Target,Facing,false,false) || !Hero->GetActorLocation().Equals(Target,2.))
        {bFailed=true;Hero->Notify(TEXT("Railway gate blocked; explore using the map."));return;}
        PC->SetControlRotation(FRotator(-14.,Facing.Yaw,0.));
        if(bReturning&&R.bHeroSnapshot)
        {
            Hero->Inventory=R.HeroInventory;Hero->XP=R.HeroXP;Hero->Money=R.HeroMoney;
            Hero->Bands=R.HeroBands;Hero->Special=R.HeroSpecial;Hero->AdventureLoot=R.HeroLoot;
            Hero->AdventureBundles=R.HeroBundles;Hero->bStarterAxe=R.bAxe;Hero->bStarterGuide=R.bGuide;
            Hero->StarterJournal=R.HeroJournal;
            if(R.HeroPalette>=0)Hero->ApplyHeroPalette(R.HeroPalette,false);
        }
        R.Arrival.begin(FPlatformTime::Seconds());bPlaced=true;return;
    }
    if(!bReady)
    {
        const Gate Required=bReturning?R.Trip.From:Gate::Hire;
        const auto Result=R.Arrival.sample(FPlatformTime::Seconds(),DeltaSeconds,standing(Hero),Hero->GetVelocity().Size2D(),location(R.Walk,foot(Hero))==Required);
        if(Result==Support::Failed){bFailed=true;Hero->Notify(TEXT("Railway gate could not be verified."));return;}
        if(Result!=Support::Grounded)return;
        bReady=R.Trip.land(Required,true);
        R.Walk.Sign=Required==Gate::Outside?-1:1;
        UE_LOG(LogR48Link,Display,TEXT("EBM_SHOWCASE WORLD grounded=%d gate=%s returning=%d"),bReady?1:0,label(Required),bReturning?1:0);
        if(!bReady){bFailed=true;return;}
    }
    if(R.Trip.Stage!=Phase::Village)return;
    const FVector Player=Hero->GetActorLocation();
    for(int I=1; I<R.Walk.Count; ++I)
    {
        const Point P=R.Walk.Path[I-1],Q=R.Walk.Path[I];
        const FVector A(P.X,P.Y,P.Z+12.),B(Q.X,Q.Y,Q.Z+12.);
        if(FVector::DistSquared2D(Player,A)>10000.*10000.)continue;
        DrawDebugLine(GetWorld(),A,B,FColor(25,235,197),false,0.f,0,9.f);
    }
}

void AR48ShowcaseMode::TryRail(AEBMCharacter* Hero)
{
    using namespace R48Transfer;
    auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!bReady||bFailed||!Hero||!Link||!Link->Transit||!standing(Hero))return;
    auto& R=*Link->Transit;
    const Gate Place=location(R.Walk,foot(Hero));
    if(Place==Gate::Neither||!R.Stable(GetWorld())||!R.Trip.transfer(Place,true))return;
    R.HeroInventory=Hero->Inventory;R.HeroXP=Hero->XP;R.HeroMoney=Hero->Money;R.HeroBands=Hero->Bands;
    R.HeroSpecial=Hero->Special;R.HeroLoot=Hero->AdventureLoot;R.HeroBundles=Hero->AdventureBundles;
    R.bAxe=Hero->bStarterAxe;R.bGuide=Hero->bStarterGuide;R.HeroJournal=Hero->StarterJournal;
    R.HeroPalette=Hero->HeroPaletteIndex;R.bHeroSnapshot=true;
    UE_LOG(LogR48Link,Display,TEXT("EBM_SHOWCASE DEPART gate=%s rail_purse=%d"),label(Place),R.Trip.Wallet);
    UGameplayStatics::OpenLevel(GetWorld(),FName(TEXT("/Engine/Maps/Entry")),true,TEXT("game=/Script/ElasticBandManV2.EBMGornergratMode"));
}

void AR48ShowcaseController::BeginPlay()
{
    Super::BeginPlay();
    FInputModeGameAndUI Mode;
    Mode.SetHideCursorDuringCapture(false);
    SetInputMode(Mode);
    if(auto* Viewport=GetWorld()->GetGameViewport())
    {
        Viewport->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
        Viewport->SetMouseLockMode(EMouseLockMode::DoNotLock);
    }
    UE_LOG(LogR48Link,Display,TEXT("EBM_SHOWCASE_CAMERA capture=left_drag raw_axes=1"));
}

void AR48ShowcaseController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if(!InputComponent)return;
    for(const FKey& Key:{EKeys::MouseX,EKeys::MouseY})
        InputComponent->BindAxisKey(Key).bConsumeInput=false;
}
void AR48ShowcaseController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    auto* Hero=Cast<AEBMCharacter>(GetPawn());
    if(Hero&&!Hero->bHeroPalettePicker&&!bMiniMapExpanded&&!bKeyMarkerSettingsOpen&&
       WasInputKeyJustPressed(EKeys::J))
        if(auto* Mode=GetWorld()->GetAuthGameMode<AR48ShowcaseMode>())Mode->TryRail(Hero);
}

void AR48ShowcaseHUD::DrawHUD()
{
    Super::DrawHUD();
    using namespace R48Transfer;
    auto* Hero=Cast<AEBMCharacter>(GetOwningPawn());
    auto* PC=Cast<AEBMController>(GetOwningPlayerController());
    auto* Link=UR48TransferInstance::Active(GetWorld());
    if(!Hero||!PC||PC->bMiniMapExpanded||PC->bKeyMarkerSettingsOpen||Hero->bHeroPalettePicker||
       !Canvas||!GEngine||!Link||!Link->Transit||Link->Transit->Trip.Stage!=Phase::Village)return;
    const auto& R=*Link->Transit;
    const Gate Place=standing(Hero)?location(R.Walk,foot(Hero)):Gate::Neither;
    if(Place==Gate::Neither)return;
    const float X=Canvas->ClipX*.5f-151.f,Y=Canvas->ClipY*.77f;
    DrawRect(FLinearColor(.008f,.025f,.035f,.9f),X,Y,302.f,42.f);
    DrawText(TEXT("J   Railway to Zermatt GGB"),FLinearColor(1.f,.68f,.15f),X+12.f,Y+8.f,GEngine->GetMediumFont(),1.f,false);
}