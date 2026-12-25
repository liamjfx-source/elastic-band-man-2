#include "R48WalkMode.h"

#include "R48Pedestrian.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogR48Walk,Log,All);

namespace R48Walk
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

}

struct FR48WalkSession
{
    FString Run,Access,Hash,File;
    R48Walk::Guide Route;
    TArray<FVector> Lifts;
    TWeakObjectPtr<ACharacter> Player;
    double Started=FPlatformTime::Seconds();
    int32 Frames=0;
    bool Finished=false;

    bool Read(UWorld* World)
    {
        TArray<FString> Lines;
        const int64 Size=IFileManager::Get().FileSize(*File);
        if(Size<80 || Size>96000 || !FFileHelper::LoadFileToStringArray(Lines,*File) ||
            Lines.Num()<12 || Lines.Num()>R48Walk::Limit+7 ||
            Lines[0]!=FString::Printf(TEXT("R48W1 %s %s %s"),*Run,*Access,*Hash) ||
            !R48Walk::LiftLocations(World,Lifts))return false;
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
            else if(!Route.add(P))return false;
        }
        return Route.begin();
    }

    bool Spawn(UWorld* World,APlayerController* PC)
    {
        UClass* Type=FindObject<UClass>(nullptr,TEXT("/Script/ElasticBandManV2.EBMCharacter"));
        if(!Type || !Type->IsChildOf(ACharacter::StaticClass()) || PC->GetPawn())return false;
        const auto& Start=Route.Path[0];
        const FVector Position(Start.X,Start.Y,Start.Z+R48Walk::Stand);
        const auto& Next=Route.Path[1];
        const FRotator Facing=FVector(Next.X-Start.X,Next.Y-Start.Y,0.).Rotation();
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        auto* Character=World->SpawnActor<ACharacter>(Type,Position,Facing,Params);
        if(!Character || !Character->GetActorLocation().Equals(Position,.1))return false;
        PC->Possess(Character);
        if(PC->GetPawn()!=Character)return false;
        const auto* Capsule=Character->GetCapsuleComponent();
        const auto* Move=Character->GetCharacterMovement();
        if(!Capsule || !Move || !FMath::IsNearlyEqual(Capsule->GetScaledCapsuleRadius(),38.f) ||
           !FMath::IsNearlyEqual(Capsule->GetScaledCapsuleHalfHeight(),90.f) ||
           Move->GetWalkableFloorZ()>.85f || Move->MaxStepHeight<15.f)return false;
        Player=Character;
        UE_LOG(LogR48Walk,Display,TEXT("EBM_R48_WALK_BODY points=%d length_cm=%.2f radius=38 half=90"),
            Route.Count,Route.Length);
        return true;
    }

    void Stop(const TCHAR* Why)
    {
        Finished=true;
        if(Why)
        {
            UE_LOG(LogR48Walk,Error,TEXT("EBM_R48_WALK_FAIL %s reason=%s at=%d dir=%d drift_cm=%.2f height_cm=%.2f"),
                *Run,Why,Route.Target,Route.Sign,Route.PeakDrift,Route.PeakHeight);
        }
        else
        {
            UE_LOG(LogR48Walk,Display,TEXT("EBM_R48_WALK_END %s frames=%d seconds=%.2f covered_cm=%.2f drift_cm=%.2f height_cm=%.2f speed_cm_s=%.2f"),
                *Run,Route.Frames,Route.Clock,Route.Covered,Route.PeakDrift,Route.PeakHeight,Route.MaxSpeed);
        }
        FPlatformMisc::RequestExit(false);
    }
};

AR48WalkMode::AR48WalkMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    PlayerControllerClass=APlayerController::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
    HUDClass=nullptr;
}

void AR48WalkMode::RestartPlayer(AController*) {}

void AR48WalkMode::StartPlay()
{
    Super::StartPlay();
    UWorld* W=GetWorld();
    const TCHAR* Cmd=FCommandLine::Get();
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_COPY"));
    const FString Level=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_LEVEL"));
    const FString Run=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_ID"));
    const FString Access=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_ACCESS"));
    const FString Hash=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_HASH"));
    FString Active=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    FString Wanted=Root;
    FPaths::NormalizeDirectoryName(Active);
    FPaths::NormalizeDirectoryName(Wanted);
    if (!W || W->WorldType!=EWorldType::Game || W->GetNetMode()!=NM_Standalone ||
        !FParse::Param(Cmd,TEXT("game")) || !FParse::Param(Cmd,TEXT("EBMR48WalkRuntime")) ||
        !FParse::Param(Cmd,TEXT("unattended")) || !FParse::Param(Cmd,TEXT("NoAutoSave")) ||
        IsRunningCommandlet() || Root.IsEmpty() || !Active.Equals(Wanted,ESearchCase::IgnoreCase) ||
        !Level.StartsWith(TEXT("/Game/Maps/")) || !Level.Contains(TEXT("/AlpineSkiTrade")) ||
        W->GetPackage()->GetName()!=Level || !R48Walk::Hex(Run,32) || !R48Walk::Hex(Access,32) ||
        Access==Run || !R48Walk::Hex(Hash,64))
    {
        UE_LOG(LogR48Walk,Error,TEXT("EBM_R48_WALK_FAIL wrong session, no query or exit"));
        SetActorTickEnabled(false);
        return;
    }
    Session=MakeShared<FR48WalkSession>();
    Session->Run=Run;
    Session->Access=Access;
    Session->Hash=Hash;
    Session->File=FPaths::Combine(Root,TEXT("Saved/R48"),TEXT("Walk-")+Run+TEXT(".path"));
    UE_LOG(LogR48Walk,Display,TEXT("EBM_R48_WALK_BEGIN %s access=%s"),*Run,*Access);
    SetActorTickEnabled(true);
}

void AR48WalkMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Session || Session->Finished)return;
    auto& S=*Session;
    const double Age=FPlatformTime::Seconds()-S.Started;
    if(++S.Frames<25 || Age<2.)return;
    if(Age>680.)return S.Stop(TEXT("timeout"));
    UWorld* W=GetWorld();
    if(!W || W->GetAuthGameMode()!=this || !W->GetPhysicsScene())return S.Stop(TEXT("inactive"));
    APlayerController* PC=W->GetFirstPlayerController();
    if(!PC)return S.Stop(TEXT("no_player_controller"));
    if(!S.Route.Ready)
    {
        if(!S.Read(W))return S.Stop(TEXT("bad_route_or_lift"));
        if(!S.Spawn(W,PC))return S.Stop(TEXT("character_at_control"));
        return;
    }
    auto* Hero=S.Player.Get();
    if(!Hero || PC->GetPawn()!=Hero || !Hero->GetActorEnableCollision() ||
       !Hero->IsActorTickEnabled() || PC->IsMoveInputIgnored() ||
       !Hero->GetCapsuleComponent()->IsQueryCollisionEnabled())return S.Stop(TEXT("player_state"));
    auto* Motion=Hero->GetCharacterMovement();
    if(!Motion || !Motion->IsActive())return S.Stop(TEXT("movement"));
    const FVector P=Hero->GetActorLocation();
    const bool Grounded=Motion->MovementMode==MOVE_Walking && Motion->IsMovingOnGround() &&
        Motion->CurrentFloor.IsWalkableFloor() &&
        !Motion->CurrentFloor.HitResult.bStartPenetrating && !Hero->GetAttachParentActor();
    const R48Walk::State State{{P.X,P.Y,P.Z-R48Walk::Stand},Hero->GetVelocity().Size2D(),Grounded};
    R48Walk::Input Drive;
    using Step=R48Walk::Result;
    switch(S.Route.advance(State,DeltaSeconds,Drive))
    {
        case Step::Settling:
        case Step::Pause:return;
        case Step::Start:
            UE_LOG(LogR48Walk,Display,TEXT("EBM_R48_WALK_OUT %s grounded=1"),*S.Run);
            return;
        case Step::Steer:
        {
            const FVector Move(Drive.X,Drive.Y,0.);
            const FVector Forward=Move.GetSafeNormal();
            PC->SetControlRotation(FRotator(-12.,Forward.Rotation().Yaw,0.));
            Hero->AddMovementInput(Forward,static_cast<float>(Move.Size()));
            return;
        }
        case Step::Return:
            UE_LOG(LogR48Walk,Display,TEXT("EBM_R48_WALK_TURN %s grounded=1 distance_cm=%.2f"),
                *S.Run,S.Route.Covered);
            return;
        case Step::Done:
        {
            TArray<FVector> Last;
            if(!R48Walk::LiftLocations(W,Last) || Last!=S.Lifts)return S.Stop(TEXT("moved_lift"));
            return S.Stop(nullptr);
        }
        case Step::Lost:return S.Stop(TEXT("off_path"));
        case Step::Stalled:return S.Stop(TEXT("stalled"));
        case Step::Unsupported:return S.Stop(TEXT("not_walking"));
        case Step::Discontinuous:return S.Stop(TEXT("discontinuity"));
        default:return S.Stop(TEXT("invalid_sample"));
    }
}
