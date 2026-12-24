#include "R48SiteMode.h"

#include "R48SiteGrid.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogR48Site,Log,All);

namespace R48Site
{
static bool Hex(const FString& S,int32 Size)
{
    if (S.Len()!=Size) return false;
    for (int32 I=0;I<Size;++I)
    {
        const TCHAR C=S[I];
        if (!((C>='0' && C<='9') || (C>='a' && C<='f'))) return false;
    }
    return true;
}

static ESurface Classify(const AActor* Actor)
{
    if (!Actor) return ESurface::Missing;
    const FString Label=Actor->GetActorNameOrLabel().ToLower().Replace(TEXT("_"),TEXT(" "));
    for (const TCHAR* Word:{TEXT("ceiling"),TEXT("roof"),TEXT("canopy"),TEXT("bridge"),
        TEXT("bench"),TEXT("wall"),TEXT("loft"),TEXT("hut"),TEXT("water"),TEXT("tree"),
        TEXT("boulder"),TEXT("vehicle"),TEXT("bus stop")})
        if (Label.Contains(Word)) return ESurface::Missing;
    for (const TCHAR* Word:{TEXT("pavement"),TEXT("walk"),TEXT("footpath"),TEXT("path"),
        TEXT("stairs"),TEXT("road"),TEXT("village"),TEXT("street"),TEXT("ramp"),
        TEXT("entrance"),TEXT("hire"),TEXT("trade"),TEXT("floor"),TEXT("shop"),
        TEXT("lodge"),TEXT("door"),TEXT("house"),TEXT("lift"),TEXT("station"),
        TEXT("piste"),TEXT("trail"),TEXT("meadow run"),TEXT("jump"),TEXT("course"),TEXT("park")})
        if (Label.Contains(Word)) return ESurface::Transit;
    for (const TCHAR* Word:{TEXT("terrain"),TEXT("landscape"),TEXT("snow"),TEXT("powder"),
        TEXT("ground"),TEXT("hillside")})
        if (Label.Contains(Word)) return ESurface::Ground;
    return ESurface::Transit;
}

struct FPhysics
{
    UWorld* World;
    FCollisionQueryParams Params;
    FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,HalfHeight);
    int32 GroundHits=0,TransitHits=0;
    TMap<TWeakObjectPtr<AActor>,ESurface> Kinds;

    explicit FPhysics(UWorld* InWorld):World(InWorld),Params(SCENE_QUERY_STAT(R48Site),false)
    {
        Params.bFindInitialOverlaps=true;
    }

    FFloor Floor(double Px,double Py,double Top,double Bottom)
    {
        FHitResult Hit;
        if (!World->LineTraceSingleByChannel(Hit,{Px,Py,Top},{Px,Py,Bottom},ECC_Pawn,Params)
            || !Hit.IsValidBlockingHit() || !Hit.GetActor() || !Hit.GetComponent()
            || Hit.ImpactNormal.Z<.95 || !FMath::IsFinite(Hit.ImpactPoint.Z)) return {};
        const TWeakObjectPtr<AActor> Key(Hit.GetActor());
        ESurface* Type=Kinds.Find(Key);
        if (!Type) Type=&Kinds.Add(Key,Classify(Hit.GetActor()));
        ESurface Result=*Type;
        if (Result==ESurface::Ground && Hit.GetComponent()->Mobility==EComponentMobility::Movable)
            Result=ESurface::Transit;
        if (Result==ESurface::Ground) ++GroundHits;
        if (Result==ESurface::Transit) ++TransitHits;
        return {Hit.ImpactPoint.Z,Result};
    }

    bool Open(FPoint A,FPoint B)
    {
        FHitResult Hit;
        const bool Blocked=World->SweepSingleByChannel(Hit,{A.Xcm,A.Ycm,A.Zcm},
            {B.Xcm,B.Ycm,B.Zcm},FQuat::Identity,ECC_Pawn,Shape,Params);
        return !Blocked && !Hit.bStartPenetrating && !Hit.bBlockingHit;
    }

    bool Contact(double Px,double Py,double Hz)
    {
        FHitResult Hit;
        return World->SweepSingleByChannel(Hit,{Px,Py,Hz+135.},{Px,Py,Hz-80.},
                FQuat::Identity,ECC_Pawn,Shape,Params) && Hit.IsValidBlockingHit()
            && Hit.ImpactNormal.Z>=.95 && FMath::Abs(Hit.ImpactPoint.Z-Hz)<=12.;
    }

    void Diagnose() const
    {
        for (int32 Detail=0; Detail<2; ++Detail)
        {
            FCollisionQueryParams Q=Params;
            Q.bTraceComplex=Detail!=0;
            FHitResult Hit;
            const bool Any=World->LineTraceSingleByChannel(Hit,{X,Y,22000.},{X,Y,-1000.},ECC_Pawn,Q);
            UE_LOG(LogR48Site,Display,TEXT("R48_SITE_DIAG complex=%d hit=%d inside=%d z=%.3f normal=%.3f"),
                Detail,int32(Any),int32(Hit.bStartPenetrating),Hit.ImpactPoint.Z,Hit.ImpactNormal.Z);
        }
    }
};

static bool Lifts(UWorld* World,TArray<FVector>& Ends)
{
    const FName Tags[]={
        TEXT("EBM_ALPINE_VILLAGE_LIFT_BASE"),TEXT("EBM_ALPINE_VILLAGE_LIFT_SUMMIT"),
        TEXT("EBM_EXTRA_LIFT_BASE_MEADOW"),TEXT("EBM_EXTRA_LIFT_SUMMIT_MEADOW"),
        TEXT("EBM_EXTRA_LIFT_BASE_PARK"),TEXT("EBM_EXTRA_LIFT_SUMMIT_PARK")};
    bool Seen[6]{};
    Ends.SetNum(6);
    int32 Found=0;
    for (TActorIterator<AActor> It(World);It;++It)
    {
        for (int32 I=0;I<6;++I)
        {
            if (!It->ActorHasTag(Tags[I])) continue;
            if (Seen[I]) return false;
            Ends[I]=It->GetActorLocation();
            if (Ends[I].ContainsNaN()) return false;
            Seen[I]=true;
            ++Found;
        }
    }
    return Found==6;
}
}

struct FR48SiteSession
{
    R48Site::FGrid Grid;
    R48Site::FPhysics Query;
    TArray<FVector> Endpoints;
    FString Id,Hash,Path;
    int32 Frames=0;
    double Started=FPlatformTime::Seconds();
    bool Finished=false;

    explicit FR48SiteSession(UWorld* InWorld):Query(InWorld) {}

    bool Write() const
    {
        TArray<FString> Lines;
        Lines.Reserve(R48Site::Count+8);
        Lines.Add(FString::Printf(TEXT("R48R1 %s %s"),*Id,*Hash));
        for (int32 I=0; I<Endpoints.Num(); ++I)
        {
            const FVector& P=Endpoints[I];
            Lines.Add(FString::Printf(TEXT("L %d %.2f %.2f %.2f"),I,P.X,P.Y,P.Z));
        }
        for (const R48Site::FCell& P:Grid.Cells)
            Lines.Add(FString::Printf(TEXT("%d %d"),P.Height,P.Flags));
        Lines.Add(FString::Printf(TEXT("END %d %d %d %d %d %d %d"),R48Site::Count,
            Grid.Lines,Grid.Sweeps,Grid.Usable,Grid.Edges,Query.GroundHits,Query.TransitHits));
        return FFileHelper::SaveStringArrayToFile(Lines,*Path,
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
    }

    void Stop(const TCHAR* Reason)
    {
        Finished=true;
        if (Reason)
        {
            UE_LOG(LogR48Site,Error,TEXT("EBM_R48_SITE_FAIL %s reason=%s control=%d floor_cm=%.3f"),
                *Id,Reason,static_cast<int32>(Grid.State),Grid.Control.Height);
        }
        else
        {
            UE_LOG(LogR48Site,Display,TEXT("EBM_R48_SITE_RUNTIME %s samples=%d usable=%d edges=%d ground=%d"),
                *Id,R48Site::Count,Grid.Usable,Grid.Edges,Query.GroundHits);
        }
        FPlatformMisc::RequestExit(false);
    }
};

AR48SiteMode::AR48SiteMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    PlayerControllerClass=APlayerController::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
    HUDClass=nullptr;
}

void AR48SiteMode::RestartPlayer(AController*)
{
    // Leave the independent measurement process unpossessed. No gameplay pawn,
    // loadout or profile initialisation. Never call the normal game's mode.
}

void AR48SiteMode::StartPlay()
{
    Super::StartPlay();
    UWorld* W=GetWorld();
    const TCHAR* Cmd=FCommandLine::Get();
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_COPY"));
    const FString Level=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_LEVEL"));
    const FString Run=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_ID"));
    const FString Expected=FPlatformMisc::GetEnvironmentVariable(TEXT("EBM_R48_HASH"));
    FString Active=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    FString Wanted=Root;
    FPaths::NormalizeDirectoryName(Active);
    FPaths::NormalizeDirectoryName(Wanted);
    if (!W || W->WorldType!=EWorldType::Game || W->GetNetMode()!=NM_Standalone ||
        !FParse::Param(Cmd,TEXT("game")) || !FParse::Param(Cmd,TEXT("EBMR48SiteRuntime")) ||
        !FParse::Param(Cmd,TEXT("unattended")) || !FParse::Param(Cmd,TEXT("NoAutoSave")) ||
        IsRunningCommandlet() || Root.IsEmpty() || !Active.Equals(Wanted,ESearchCase::IgnoreCase) ||
        !Level.StartsWith(TEXT("/Game/Maps/")) || !Level.Contains(TEXT("/AlpineSkiTrade")) ||
        W->GetOutermost()->GetName()!=Level || !R48Site::Hex(Run,32) || !R48Site::Hex(Expected,64))
    {
        UE_LOG(LogR48Site,Error,TEXT("EBM_R48_SITE_FAIL wrong standalone session, no inspection or quit"));
        SetActorTickEnabled(false);
        return;
    }
    Survey=MakeShared<FR48SiteSession>(W);
    Survey->Id=Run;
    Survey->Hash=Expected;
    Survey->Path=FPaths::Combine(Root,TEXT("Saved/R48"),TEXT("Runtime-")+Run+TEXT(".grid"));
    UE_LOG(LogR48Site,Display,TEXT("EBM_R48_SITE_BEGIN %s standalone=1"),*Run);
    SetActorTickEnabled(true);
}

void AR48SiteMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Survey || Survey->Finished) return;
    FR48SiteSession& S=*Survey;
    if (++S.Frames<25 || FPlatformTime::Seconds()-S.Started<2.) return;
    UWorld* W=GetWorld();
    if (!W || W!=S.Query.World || W->GetAuthGameMode()!=this || !W->GetPhysicsScene())
        return S.Stop(TEXT("inactive_physics"));
    if (W->GetFirstPlayerController() && W->GetFirstPlayerController()->GetPawn())
        return S.Stop(TEXT("unexpected_pawn"));
    if (!S.Grid.Row)
    {
        if (!R48Site::Lifts(W,S.Endpoints)) return S.Stop(TEXT("lift_controls"));
        if (S.Grid.Begin(S.Query)!=R48Site::EControl::Ready)
        {
            S.Query.Diagnose();
            return S.Stop(TEXT("hire_control"));
        }
    }
    for (int32 Part=0; Part<5 && S.Grid.Row<R48Site::Side; ++Part)
        if (!S.Grid.ScanRow(S.Query)) return S.Stop(TEXT("interrupted"));
    if (S.Grid.Row<R48Site::Side) return;
    TArray<FVector> AtEnd;
    const bool SameLifts=R48Site::Lifts(W,AtEnd) && AtEnd==S.Endpoints;
    if (!S.Grid.Stable(S.Query,SameLifts)) return S.Stop(TEXT("changed_lifts_or_floor"));
    if (!S.Write()) return S.Stop(TEXT("no_output"));
    S.Stop(nullptr);
}
