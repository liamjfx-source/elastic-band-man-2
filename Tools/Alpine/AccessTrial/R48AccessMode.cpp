#include "R48AccessMode.h"

#include "R48AccessGrid.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogR48Access,Log,All);

namespace R48Access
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

struct FProbe
{
    UWorld* World;
    FCollisionQueryParams Params;
    FCollisionShape Body=FCollisionShape::MakeCapsule(Radius,HalfHeight);
    explicit FProbe(UWorld* W):World(W),Params(SCENE_QUERY_STAT(R48AccessProbe),false)
    {
        Params.bFindInitialOverlaps=true;
    }
    FSupport Floor(double Px,double Py,double Top,double Bottom) const
    {
        FHitResult Hit;
        if (!World->LineTraceSingleByChannel(Hit,{Px,Py,Top},{Px,Py,Bottom},ECC_Pawn,Params) ||
            !Hit.IsValidBlockingHit() || !Hit.GetActor() || !Hit.GetComponent() ||
            Hit.ImpactNormal.Z<.85 || Hit.GetComponent()->Mobility==EComponentMobility::Movable)
            return {};
        const FString Label=Hit.GetActor()->GetActorNameOrLabel().ToLower();
        for (const TCHAR* Word:{TEXT("roof"),TEXT("ceiling"),TEXT("bench"),TEXT("canopy"),
            TEXT("wall"),TEXT("boulder"),TEXT("water"),TEXT("vehicle"),TEXT("tree")})
            if (Label.Contains(Word)) return {};
        return {Hit.ImpactPoint.Z,true};
    }
    bool Contact(double Px,double Py,double Hz) const
    {
        FHitResult Hit;
        return World->SweepSingleByChannel(Hit,{Px,Py,Hz+125.},{Px,Py,Hz+60.},
            FQuat::Identity,ECC_Pawn,Body,Params) && Hit.IsValidBlockingHit() &&
            Hit.ImpactNormal.Z>=.85 && FMath::Abs(Hit.Location.Z-HalfHeight-Hz)<=8.;
    }
    bool Open(double Ax,double Ay,double Az,double Bx,double By,double Bz) const
    {
        FHitResult Hit;
        const bool Same=Ax==Bx && Ay==By;
        const bool Blocked=World->SweepSingleByChannel(Hit,{Ax,Ay,Az+99.},{Bx,By,Bz+(Same?102.:99.)},
            FQuat::Identity,ECC_Pawn,Body,Params);
        return !Blocked && !Hit.bStartPenetrating && !Hit.bBlockingHit;
    }
};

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

static bool VerifyBody()
{
    UClass* HeroClass=FindObject<UClass>(nullptr,TEXT("/Script/ElasticBandManV2.EBMCharacter"));
    if (!HeroClass || !HeroClass->IsChildOf(ACharacter::StaticClass())) return false;
    const ACharacter* Hero=HeroClass->GetDefaultObject<ACharacter>();
    const auto* Capsule=Hero?Hero->GetCapsuleComponent():nullptr;
    const auto* Movement=Hero?Hero->GetCharacterMovement():nullptr;
    if (!Capsule || !Movement || Movement->GetWalkableFloorZ()>.85f || Movement->MaxStepHeight<15.f)
        return false;
    const float R=Capsule->GetUnscaledCapsuleRadius(),H=Capsule->GetUnscaledCapsuleHalfHeight();
    UE_LOG(LogR48Access,Display,TEXT("EBM_R48_ACCESS_BODY radius=%.2f half=%.2f"),R,H);
    return FMath::IsNearlyEqual(R,Radius) && FMath::IsNearlyEqual(H,HalfHeight);
}
}

struct FR48AccessSession
{
    FString Run,Parent,Hash,File;
    R48Access::FProbe Probe;
    R48Access::FSearch Search;
    TArray<FVector> Lifts;
    double Started=FPlatformTime::Seconds();
    double Expected=0.;
    int32 Frames=0;
    bool Finished=false;

    explicit FR48AccessSession(UWorld* W):Probe(W) {}

    bool Write() const
    {
        TArray<FString> Lines;
        Lines.Reserve(Search.Size+8);
        Lines.Add(FString::Printf(TEXT("R48A1 %s %s %s"),*Run,*Parent,*Hash));
        for (int32 I=0;I<Lifts.Num();++I)
        {
            const auto& P=Lifts[I];
            Lines.Add(FString::Printf(TEXT("L %d %.2f %.2f %.2f"),I,P.X,P.Y,P.Z));
        }
        for (int32 I=0;I<Search.Size;++I)
        {
            const auto& Step=Search.Queue[I];
            Lines.Add(FString::Printf(TEXT("%d %d %d %d"),Step.I(),Step.J(),Step.Height,Step.Parent));
        }
        Lines.Add(FString::Printf(TEXT("END %d %d %d %d %d %d %d %d %d %d %d %d %d"),
            Search.Size,Search.Lines,Search.Contacts,Search.Sweeps,Search.Miss,Search.Height,
            Search.Midpoint,Search.MissingSupport,Search.Obstruction,
            Search.Failure[0],Search.Failure[1],Search.Failure[2],Search.Failure[3]));
        return FFileHelper::SaveStringArrayToFile(Lines,*File,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
    }

    void Stop(const TCHAR* Reason)
    {
        Finished=true;
        if (Reason)
        {
            UE_LOG(LogR48Access,Error,TEXT("EBM_R48_ACCESS_FAIL %s reason=%s"),*Run,Reason);
        }
        else
        {
            UE_LOG(LogR48Access,Display,TEXT("EBM_R48_ACCESS_END %s reachable=%d line=%d capsule=%d"),
                *Run,Search.Size,Search.Lines,Search.Contacts+Search.Sweeps);
        }
        FPlatformMisc::RequestExit(false);
    }
};

AR48AccessMode::AR48AccessMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    PlayerControllerClass=APlayerController::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
    HUDClass=nullptr;
}

void AR48AccessMode::RestartPlayer(AController*) {}

void AR48AccessMode::StartPlay()
{
    Super::StartPlay();
    UWorld* W=GetWorld();
    const TCHAR* Cmd=FCommandLine::Get();
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_COPY"));
    const FString Level=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_LEVEL"));
    const FString Run=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_ID"));
    const FString Parent=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_PARENT"));
    const FString Hash=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_HASH"));
    const FString Control=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_CONTROL"));
    FString Active=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    FString Wanted=Root;
    FPaths::NormalizeDirectoryName(Active);
    FPaths::NormalizeDirectoryName(Wanted);
    if (!W || W->WorldType!=EWorldType::Game || W->GetNetMode()!=NM_Standalone ||
        !FParse::Param(Cmd,TEXT("game")) || !FParse::Param(Cmd,TEXT("EBMR48AccessRuntime")) ||
        !FParse::Param(Cmd,TEXT("unattended")) || !FParse::Param(Cmd,TEXT("NoAutoSave")) ||
        IsRunningCommandlet() || Root.IsEmpty() || !Active.Equals(Wanted,ESearchCase::IgnoreCase) ||
        !Level.StartsWith(TEXT("/Game/Maps/")) || !Level.Contains(TEXT("/AlpineSkiTrade")) ||
        W->GetPackage()->GetName()!=Level || !R48Access::Hex(Run,32) || !R48Access::Hex(Parent,32) ||
        Parent==Run || !R48Access::Hex(Hash,64) || !Control.IsNumeric())
    {
        UE_LOG(LogR48Access,Error,TEXT("EBM_R48_ACCESS_FAIL wrong session, no query or exit"));
        SetActorTickEnabled(false);
        return;
    }
    Survey=MakeShared<FR48AccessSession>(W);
    Survey->Run=Run;
    Survey->Parent=Parent;
    Survey->Hash=Hash;
    Survey->Expected=FCString::Atod(*Control);
    Survey->File=FPaths::Combine(Root,TEXT("Saved/R48"),TEXT("Access-")+Run+TEXT(".grid"));
    UE_LOG(LogR48Access,Display,TEXT("EBM_R48_ACCESS_BEGIN %s parent=%s"),*Run,*Parent);
    SetActorTickEnabled(true);
}

void AR48AccessMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Survey || Survey->Finished) return;
    FR48AccessSession& S=*Survey;
    if (++S.Frames<25 || FPlatformTime::Seconds()-S.Started<2.) return;
    UWorld* W=GetWorld();
    if (!W || W!=S.Probe.World || W->GetAuthGameMode()!=this || !W->GetPhysicsScene())
        return S.Stop(TEXT("inactive_physics"));
    if (W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
        return S.Stop(TEXT("unexpected_pawn"));
    if (!S.Search.Size)
    {
        if (!R48Access::VerifyBody()) return S.Stop(TEXT("character_dimensions"));
        if (!R48Access::LiftLocations(W,S.Lifts)) return S.Stop(TEXT("lift_controls"));
        if (!S.Search.Begin(S.Probe,S.Expected)) return S.Stop(TEXT("hire_control"));
    }
    if (!S.Search.Advance(S.Probe,512)) return;
    TArray<FVector> Last;
    if (!R48Access::LiftLocations(W,Last) || Last!=S.Lifts || !S.Search.Stable(S.Probe))
        return S.Stop(TEXT("moved_control"));
    if (!S.Write()) return S.Stop(TEXT("no_output"));
    S.Stop(nullptr);
}
