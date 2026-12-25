#include "R48Transfer.h"

#include "R48LinkState.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
#include "R48GateGuide.h"
#include "InputKeyEventArgs.h"
#include "Misc/Guid.h"
#include "RailTickets.h"
#endif
#include "R48Coil.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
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
    bool bQA=false,bDirect=false,bLoop=false;
    R48Transfer::Tap CardTap;
    bool bCardFinger=false,bCardStudy=false;
    int32 CardStep=0;
    double CardStart=0.;
    FVector2D LastCardContact=FVector2D::ZeroVector;
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    static constexpr bool HasAtlas=true;
    R48GateGuide::Gesture Pointer;
    bool bFinger=false;
    struct Study
    {
        FString Directory,Image;
        TOptional<FVector> Start;
        FKey Key;
        int32 Step=0,Edge=0,Painted=0,Shots=0;
        double Time=0.;
        bool Pressed=false,Released=false;
    } Inspection;
#else
    static constexpr bool HasAtlas=false;
#endif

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

bool UR48TransferInstance::Arrive(int32& Pounds,EBMAlpine::Service& Train,bool& Small)
{
    if(!Transit || GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
       !Transit->Trip.arrive(Pounds,Train,Small))return false;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK ARRIVE stop=0 money=%d visit=%d away=%.3f calls=%llu cm=%.2f speed=%.3f small=%d"),
           Pounds,Transit->Trip.Returns+1,Transit->Trip.AwaySeconds,
           static_cast<unsigned long long>(Train.arrivals()),Train.fromFirstStation(),Train.velocity(),Small?1:0);
    return true;
}

bool UR48TransferInstance::AtRail()const
{
    return Transit && Transit->Trip.Stage==R48Transfer::Phase::Platform;
}

int32 UR48TransferInstance::LoopIndex()const
{
    return Transit && Transit->bQA && Transit->bLoop ? Transit->Trip.Returns:-1;
}

bool UR48TransferInstance::InTransit()const
{
    return Transit && (Transit->Trip.Stage==R48Transfer::Phase::ToRail ||
                       Transit->Trip.Stage==R48Transfer::Phase::ToVillage);
}

bool UR48TransferInstance::Return(int32 Platform,bool bRiding,ACharacter* Hero,int32 Pounds,
                                   const EBMAlpine::Service& Train,bool Small)
{
    if(!AtRail() || GetWorld()->GetPackage()->GetName()!=TEXT("/Engine/Maps/Entry") ||
       !Transit->Trip.back(Platform,bRiding,R48Transfer::standing(Hero),Pounds,Train,Small))return false;
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK BACK gate=%s money=%d calls=%llu remaining=%.6f small=%d"),
           R48Transfer::label(Transit->Trip.From),Pounds,static_cast<unsigned long long>(Train.arrivals()),
           Train.remaining(),Small?1:0);
    UGameplayStatics::OpenLevel(GetWorld(),FName(*Transit->Village),true,
        TEXT("game=/Script/ElasticBandManV2.R48TransferMode"));
    return true;
}

#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
#include "R48VillageAtlas.inl"
#include "R48VillageReview.inl"
#endif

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
        Link->Transit->bLoop=FParse::Param(Cmd,TEXT("EBMRailLoop"));
        Link->Transit->bCardStudy=FParse::Param(Cmd,TEXT("EBMRailWalkExit"));
        if(Link->Transit->bCardStudy && (!Link->Transit->bQA || Link->Transit->bLoop ||
            FParse::Param(Cmd,TEXT("EBMRailGateStudy"))))
            return Stop(TEXT("card_study_needs_exit"));
        if(Link->Transit->bLoop && (!Link->Transit->bQA || !Link->Transit->bDirect))
            return Stop(TEXT("loop_needs_unattended_direct"));
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
        if(!R48VillageReview::request(*Link->Transit))return Stop(TEXT("atlas_study_request"));
#else
        if(FParse::Param(Cmd,TEXT("EBMRailGateStudy")))return Stop(TEXT("atlas_unavailable"));
#endif
    }
    Link->Transit->CardTap.hide();
    Link->Transit->bCardFinger=false;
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
    const auto Call=R.Trip.departure();
    if(!R.Trip.transfer(Place,true))return;
    R.CardTap.hide();
    UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK DEPART gate=%s money=%d next=%.3f"),
           label(Place),R.Trip.Wallet,Call.Opens);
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
    if(bGrounded)R.Trip.advance(DeltaSeconds);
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
    if(!R.bQA)return;
    if(!Solid)return Stop(TEXT("support_lost"));
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    if(!bReturning && !R.Inspection.Directory.IsEmpty())
    {
        const auto Result=R48VillageReview::tick(R,Cast<AR48TransferController>(PC),*Hero,DeltaSeconds);
        if(Result==R48VillageReview::Status::Pending)return;
        if(Result!=R48VillageReview::Status::Complete)return Stop(TEXT("atlas_review"));
    }
#endif
    // ConnectionExit uses the card that the local HUD actually drew.
    // Scripted samples exercise hit testing, not operating system devices.
    if(!bReturning && R.bCardStudy && R.CardStep)
    {
        const auto StopAt=R.bDirect?Gate::Hire:Gate::Outside;
        const auto Now=FPlatformTime::Seconds();
        if(R.Trip.Wallet!=12 || R.Trip.Returns!=0 ||
           R.Trip.Stage!=Phase::Village || location(Q,Here)!=StopAt || Now-R.CardStart>12.)
            return Stop(TEXT("card_entrance"));
        int32 Width=0,Height=0;
        PC->GetViewportSize(Width,Height);
        const Card Actual{Width,Height,StopAt,FR48TransferRuntime::HasAtlas};
        auto& Touch=R.CardTap;
        if(!Actual.same(Touch.Shown) || Touch.Painted<=R.CardStart || Now-Touch.Painted>.5)
        {
            if(R.CardStep==1)return;
            return Stop(TEXT("card_lost"));
        }
        const double U=Actual.scale();
        const int32 Stage=R.CardStep;
        const bool Press=Stage==2 || Stage==6;
        const bool Drag=Stage==3;
        const bool Release=Stage==4 || Stage==7;
        const bool Finger=!R.bDirect;
        const auto Action=Touch.read(Actual,{(191.5+(Drag?35.:0.))*U,138.*U,Now,
            Finger,Press,Press || Drag,Release});
        if((Press && Touch.Held!=Button::Transfer) || (Drag && Touch.Held!=Button::None) ||
           (Stage<7 && Action!=Button::None) || (Stage==7 && Action!=Button::Transfer))
            return Stop(TEXT("card_result"));
        ++R.CardStep;
        if(Stage<7)return;
        UE_LOG(LogR48Link,Display,TEXT("EBM_R48_CARD gate=%s sample=%s drag=0 transfer=1 money=12"),
               label(StopAt),Finger?TEXT("touch"):TEXT("mouse"));
        UseTransfer();
        if(!Link->InTransit())return Stop(TEXT("card_return"));
        return;
    }
    const auto Depart=[&]()
    {
        if(!R.bCardStudy){UseTransfer();return;}
        R.CardStart=FPlatformTime::Seconds();
        R.CardStep=1;
    };
    if(R.bDirect)
    {
        if(!bReturning){Depart();return;}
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
                Depart();
                return;
            case Step::Done:break;
            default:
                UE_LOG(LogR48Link,Error,TEXT("EBM_R48_FAIL connection walk index=%d sign=%d"),Q.Target,Q.Sign);
                return Stop(TEXT("movement"));
        }
    }
    if(R.bLoop)
    {
        const int32 Done=R.Trip.Returns;
        if(!bReturning || Done<1 || Done>3 || R.Trip.Wallet!=12-4*Done ||
           location(Q,Here)!=Gate::Hire || !R.Trip.AwayTrain.ready() ||
           R.Trip.AwayTrain.riding() || R.Trip.Compact!=(Done%2!=0))
            return Stop(TEXT("loop_landing"));
        if(Done<3)
        {
            // Let the service depart while the passenger stays in the village.
            // Exercise actual gameplay ticks, never a skip or load-time delta.
            if(R.Trip.AwaySeconds<30.)return;
            const auto& Away=R.Trip.AwayTrain;
            if(R.Trip.AwaySeconds>45. || Away.velocity()<=0. || Away.station()!=0 ||
               Away.phase()!=EBMAlpine::Phase::Moving || R.Trip.departure().Opens<=0.)
                return Stop(TEXT("loop_no_departure"));
            UseTransfer();
            return;
        }
        if(!R.Stable(World) || R.Trip.AwayTrain.arrivals()!=50 || !R.Trip.AwayTrain.doorsOpen())
            return Stop(TEXT("loop_completion"));
        UE_LOG(LogR48Link,Display,TEXT("EBM_R48_LINK COMPLETE gate=hire returns=3 money=0 home=1 walked_cm=0.00 calls=50"));
        return Stop(nullptr);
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
}

// The HUD and the controller share pixel coordinates. Avoid consuming a
// mouse event synthesized by the platform for the same touch. A held mouse
// or finger must come up before a newly visible card can accept a tap.
static R48Transfer::Button ReadR48Card(AR48TransferController& Controller,
    FR48TransferRuntime& R,R48Transfer::Gate Where)
{
    using namespace R48Transfer;
    int32 W=0,H=0;
    Controller.GetViewportSize(W,H);
    auto* Client=Controller.GetWorld()->GetGameViewport();
    float X=0.f,Y=0.f,OtherX=0.f,OtherY=0.f;
    bool Finger=false,Other=false;
    Controller.GetInputTouchState(ETouchIndex::Touch1,X,Y,Finger);
    Controller.GetInputTouchState(ETouchIndex::Touch2,OtherX,OtherY,Other);
    const bool Contact=Finger || R.bCardFinger;
    const bool Begin=Contact ? Finger && !R.bCardFinger:
        Controller.WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool End=Contact ? !Finger:Controller.WasInputKeyJustReleased(EKeys::LeftMouseButton);
    const bool Down=Contact ? Finger:Controller.IsInputKeyDown(EKeys::LeftMouseButton);
    R.bCardFinger=Finger;
    if(!Client || !Client->Viewport || !Client->Viewport->HasFocus() || Other ||
       Controller.IsInputKeyDown(EKeys::RightMouseButton) ||
       (!Contact && (Begin || Down || End) && !Controller.GetMousePosition(X,Y)))
    {
        R.CardTap.cancel();
        return Button::None;
    }
    if(Finger)R.LastCardContact=FVector2D(X,Y);
    else if(Contact)
    {
        // Some platforms zero the touch position on lift.
        if(X==0.f && Y==0.f)
        {
            X=static_cast<float>(R.LastCardContact.X);
            Y=static_cast<float>(R.LastCardContact.Y);
        }
    }
    return R.CardTap.read({W,H,Where,FR48TransferRuntime::HasAtlas},
        {X,Y,FPlatformTime::Seconds(),Contact,Begin,Down,End});
}

void AR48TransferController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    auto* Link=UR48TransferInstance::Active(GetWorld());
    auto* PlayerCharacter=Cast<ACharacter>(GetPawn());
    auto* VillageMode=GetWorld()->GetAuthGameMode<AR48TransferMode>();
    if(!Link || !Link->Transit)return;
    auto& Journey=*Link->Transit;
    if(!PlayerCharacter || !VillageMode || Journey.Trip.Stage!=R48Transfer::Phase::Village ||
       !IsLocalController() || UGameplayStatics::IsGamePaused(this) || IsMoveInputIgnored())
    {
        Journey.CardTap.hide();
        return;
    }
    const auto Where=R48Transfer::standing(PlayerCharacter) ?
        R48Transfer::location(Journey.Walk,R48Transfer::foot(PlayerCharacter)):R48Transfer::Gate::Neither;
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    const bool AtGate=Where!=R48Transfer::Gate::Neither;
    if(Link->Transit->bQA)
    {
        auto& Evidence=Link->Transit->Inspection;
        if(Evidence.Directory.IsEmpty() || !Evidence.Edge || Link->Transit->Trip.Returns)return;
        if(Evidence.Edge==1 && WasInputKeyJustPressed(Evidence.Key))
            Evidence.Pressed=HandleAtlas(DeltaTime,AtGate);
        if(Evidence.Edge==2 && WasInputKeyJustReleased(Evidence.Key))Evidence.Released=true;
        return;
    }
    if(HandleAtlas(DeltaTime,AtGate))
    {
        Journey.CardTap.hide();
        return;
    }
#else
    if(Link->Transit->bQA)return;
#endif
    if(WasInputKeyJustPressed(EKeys::T) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
    {
        VillageMode->UseTransfer();
        return;
    }
    const auto Pick=ReadR48Card(*this,Journey,Where);
    if(Pick==R48Transfer::Button::Transfer)
    {
        VillageMode->UseTransfer();
        return;
    }
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    if(Pick==R48Transfer::Button::Map)
    {
        Journey.CardTap.hide();
        Journey.Pointer.cancel();
        Journey.bFinger=false;
        bMiniMapExpanded=true;
        if(!bAtlasInitialized)ResetUnifiedAtlas();
        PlayerCharacter->StopJumping();
        return;
    }
#endif
    if(WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
        Link->Transit->Walk.Sign*=-1;

    float DX=0.f,DY=0.f;
    if(IsInputKeyDown(EKeys::RightMouseButton))GetInputMouseDelta(DX,DY);
    FRotator View=GetControlRotation();
    View.Yaw+=DX*.23+120.*GetInputAnalogKeyState(EKeys::Gamepad_RightX)*DeltaTime;
    View.Pitch=FMath::Clamp(FRotator::NormalizeAxis(View.Pitch)-DY*.23+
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
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    if(const auto* Controller=Cast<AR48TransferController>(PC); Controller && Controller->bMiniMapExpanded)
    {
        Link->Transit->CardTap.hide();
        if(const auto* Walker=Cast<AEBMCharacter>(Hero))
        {
            DrawUnifiedAtlas(*Walker);
            if(Link->Transit->bQA)++Link->Transit->Inspection.Painted;
        }
        return;
    }
#endif
    auto* Typeface=GEngine->GetMediumFont();
    if(!Typeface)return;
    const auto& Data=*Link->Transit;
    const Point Here=foot(Hero);
    const auto Which=standing(Hero)?location(Data.Walk,Here):Gate::Neither;
    const Arrow Cue=next(Data.Walk,Here);
    const bool bUphill=Data.Walk.Sign>0;
    const Card Layout{FMath::RoundToInt(Canvas->ClipX),FMath::RoundToInt(Canvas->ClipY),
        Which,FR48TransferRuntime::HasAtlas};
    auto& TapTarget=Link->Transit->CardTap;
    TapTarget.draw(Layout,FPlatformTime::Seconds());
    const float U=static_cast<float>(Layout.scale());
    if(U<=0.f)return;
    const float X=static_cast<float>(Card::Margin)*U,Y=X;
    const FLinearColor Ink(.005f,.017f,.028f,.94f),White(.93f,.97f,.96f),Teal(.17f,.83f,.72f);
    const FLinearColor Gold(1.f,.58f,.085f);
    const auto TextAt=[&](const FString& Value,float Left,float Top,float Height,float Wide,FLinearColor Colour)
    {
        float TW=0.f,TH=0.f;
        GetTextSize(Value,TW,TH,Typeface,1.f);
        const float Size=U*FMath::Min(Height/FMath::Max(TH,1.f),Wide/FMath::Max(TW,1.f));
        DrawText(Value,Colour,X+Left*U,Y+Top*U,Typeface,Size,false);
    };
    const auto Tile=[&](const Card::Box& Bounds,FLinearColor Tint)
    {
        DrawRect(Tint,X+static_cast<float>(Bounds.X)*U,Y+static_cast<float>(Bounds.Y)*U,
                 static_cast<float>(Bounds.W)*U,static_cast<float>(Bounds.H)*U);
    };
    DrawRect(Ink,X,Y,static_cast<float>(Card::Width)*U,static_cast<float>(Card::Height)*U);
    DrawRect(Teal,X,Y,4.f*U,static_cast<float>(Card::Height)*U);
#if defined(EBM_RAIL_ATLAS) && EBM_RAIL_ATLAS
    TextAt(TEXT("HIGH RIDGE    /    R48"),16,16,16,235,Teal);
    Tile(Card::Atlas,TapTarget.Held==Button::Map?Gold:Teal);
    TextAt(TEXT("M  Map"),270,16,17,62,Ink);
#else
    TextAt(TEXT("HIGH RIDGE    /    R48    /    TRANSFER"),16,16,16,323,Teal);
#endif
    const FString DestinationLabel=bUphill?TEXT("Railway transfer"):TEXT("Ski hire");
    TextAt(FString::Printf(TEXT("%s    %.0f m"),*DestinationLabel,Cue.Remaining*.01),16,45,25,321,White);
    const FString Route=Cue.OffRoute>180.?TEXT("Return to the marked path"):
        TEXT("Steep walk   /   R or D-pad up to reverse");
    TextAt(Route,16,76,16,321,White);
    if(Which!=Gate::Neither)
    {
        Tile(Card::Ride,TapTarget.Held==Button::Transfer?White:Gold);
        const FString Prompt=Which==Gate::Hire?TEXT("T / B   Direct transfer to Zermatt GGB"):
                                               TEXT("T / B   Transfer to Zermatt GGB");
        TextAt(Prompt,22,114,18,311,Ink);
    }
    else
    {
        TextAt(TEXT("Direct transfer available at ski hire"),16,115,16,320,Gold);
    }
    const auto Call=Data.Trip.departure();
    const int32 Ticks=FMath::Max(0,FMath::CeilToInt32(Call.boarding()?Call.Closes:Call.Opens));
    const FString Due=Data.Trip.Wallet<4?TEXT("A new return costs GBP 4"):
        Data.Trip.Returns==0?TEXT("Train ready at Zermatt"):
        Call.Opens<0.?TEXT("Service on hold"):
        FString::Printf(TEXT("%s %02d:%02d"),Call.boarding()?TEXT("Doors close in"):TEXT("Next train in"),
                        Ticks/60,Ticks%60);
    TextAt(FString::Printf(TEXT("GBP %d   /   %s"),Data.Trip.Wallet,*Due),16,157,16,324,Teal);
    const FVector Ahead(Cue.Aim.X-Here.X,Cue.Aim.Y-Here.Y,0.);
    if(Ahead.Size2D()<8.)return;
    const double Angle=FMath::DegreesToRadians(Ahead.Rotation().Yaw-PC->GetControlRotation().Yaw);
    const float CX=Canvas->ClipX*.5f,CY=Canvas->ClipY*.74f;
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
