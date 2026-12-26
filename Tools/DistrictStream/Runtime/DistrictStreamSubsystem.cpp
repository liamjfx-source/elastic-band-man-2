#include "DistrictStreamSubsystem.h"
#include "DistrictStreamAPI.h"
#include "DistrictStreamModel.h"
#include "../Environment/EBMDayNightCycle.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameters.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include <atomic>
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SoftObjectPath.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

// Generated from the cold-audited private stage by freeze.py.
#include "DistrictStreamCatalog.inl"

DEFINE_LOG_CATEGORY_STATIC(LogEBMDistrict, Log, All);

namespace EBMDS
{
    constexpr int32 Count = UE_ARRAY_COUNT(Catalog::Cells);
    constexpr int32 BatchCount = UE_ARRAY_COUNT(Catalog::Items);
    constexpr int32 IntentCount = static_cast<int32>(EIntent::Count);
    constexpr int64 MiB = 1048576;
    static_assert(Count > 0 && BatchCount >= Count, "Missing district manifest");

    static bool Ticket(const TCHAR* Name)
    {
        FString Supplied;
        return FParse::Value(FCommandLine::Get(), Name, Supplied) &&
               Supplied.Equals(Catalog::Seal, ESearchCase::CaseSensitive);
    }

    static bool Candidate(const UWorld* W)
    {
        return W && W->IsGameWorld() && W->GetPackage()->GetName().Equals(
            Catalog::Map, ESearchCase::CaseSensitive);
    }

    static bool SourceSize(const TCHAR* Package, int64 Bytes)
    {
        // Cooked platforms remap packages to containers. The private cook list
        // and the manifest tag in the cooked level replace loose file sizes.
        if (FPlatformProperties::RequiresCookedData()) return true;
        const FString Path = FPaths::ProjectContentDir() / (FString(Package).Mid(6) + TEXT(".umap"));
        return IFileManager::Get().FileSize(*Path) == Bytes;
    }

    bool Pilot(const UWorld* W)
    {
        static const bool Requested = Ticket(TEXT("EBMDistrictStream=")) &&
            FParse::Param(FCommandLine::Get(), TEXT("EBMDynamicDayNight"));
        if (!Requested || !Candidate(W) || W->GetNetMode() != NM_Standalone) return false;
#if PLATFORM_IOS || PLATFORM_ANDROID
        if (!Catalog::IsPhone) return false;
#endif
        static const bool CorrectHost = SourceSize(Catalog::Map, Catalog::MapBytes);
        return CorrectHost;
    }

    bool Phone(const UWorld* W)
    {
        return Catalog::IsPhone && Pilot(W);
    }

    enum class EPhase : uint8 { Cold, Loading, Visible, Draining, Rejected };

    struct FResident
    {
        EPhase Phase = EPhase::Cold;
        TWeakObjectPtr<ULevelStreamingDynamic> Stream;
        TWeakObjectPtr<ULevel> Scene;
        TArray<TWeakObjectPtr<UObject>> Witnesses;
        TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Materials;
        double Since = 0.;
        double Near = -100.;
        bool bWanted = false;
        bool bFault = false;
        bool bWarned = false;
        bool bRenderReady = false;
        bool Charged() const
        {
            return Phase == EPhase::Loading || Phase == EPhase::Visible || Phase == EPhase::Draining;
        }
    };

    struct FStreamHeadroom
    {
        int64 FreePhysical = 0;
        int64 FreeCommit = 0;
        int64 Physical = 0;
        int64 Virtual = 0;
        int64 PeakPhysical = 0;
        int64 PeakVirtual = 0;

        void Sample()
        {
            const auto Stats = FPlatformMemory::GetStats();
            FreePhysical = static_cast<int64>(Stats.AvailablePhysical);
            Physical = static_cast<int64>(Stats.UsedPhysical);
            Virtual = static_cast<int64>(Stats.UsedVirtual);
            PeakPhysical = static_cast<int64>(Stats.PeakUsedPhysical);
            PeakVirtual = static_cast<int64>(Stats.PeakUsedVirtual);
            // Virtual address space on mobile is not a page-file commitment limit.
            FreeCommit = -1;
#if PLATFORM_WINDOWS
            MEMORYSTATUSEX Status = {};
            Status.dwLength = sizeof(Status);
            FreeCommit = ::GlobalMemoryStatusEx(&Status) ? static_cast<int64>(Status.ullAvailPageFile) : 0;
#endif
        }

        bool RoomFor(int64 Pending) const
        {
            const FLimits& L = Catalog::Budget;
#if PLATFORM_WINDOWS
            // Also protect Windows D02 emulation. Failed queries return zero.
            if (FreeCommit <= L.CommitReserve + Pending) return false;
#endif
            return FreePhysical > L.PhysicalReserve + Pending;
        }
    };

    static FVector2D Ground(const FVector& P) { return FVector2D(P.X, P.Y); }

    static AEBMDayNightCycle* FindClock(UWorld& W)
    {
        AEBMDayNightCycle* Result = nullptr;
        for (TActorIterator<AEBMDayNightCycle> It(&W); It; ++It)
        {
            if (Result || !It->IsActorTickEnabled()) return nullptr;
            Result = *It;
        }
        return Result;
    }
}

// No world or UObject is strongly owned here. Only UWorld's streaming list
// can keep an active sublevel alive. The proxy meshes belong to H01's child.
struct FEBMDistrictRun
{
    TArray<EBMDS::FResident> Active;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Proxies;
    TWeakObjectPtr<AEBMDayNightCycle> Clock;
    TWeakObjectPtr<AActor> Track;
    TFunction<bool(EBMDS::EAtlasState)> AtlasAction;
    double AtlasDeadline = 0.;
    EBMDayNight::Room Schedule;
    EBMDS::FHint Hints[EBMDS::IntentCount];
    EBMDS::FStreamHeadroom Memory;
    TSharedRef<std::atomic<bool>, ESPMode::ThreadSafe> Trim =
        MakeShared<std::atomic<bool>, ESPMode::ThreadSafe>(false);
    FVector2D Previous = FVector2D::ZeroVector;
    FVector2D PreviousView = FVector2D::ZeroVector;
    TWeakObjectPtr<AActor> PreviousTarget;
    double LastSample = 0., Next = 0., NextClock = 0., NextReport = 0., NextMemory = 0.;
    double ResumeAfter = 0., NextGC = 0., NextOwnerCheck = 0.;
    float WindowLevel = 0.f;
    bool bValid = false;
    bool bPressure = false;
    bool bProfile = false;
    bool bProxyOnly = false;
    bool bRequestGC = false;
    bool bAdmissionBlocked = false;
    int32 Accepted = 0, Retired = 0, Failed = 0;
    int64 PeakCharge = 0;
    double WorstLatency = 0.;
    double PreviousTick = 0.;
    TArray<float> FrameMs;

    bool Bind(UWorld& World)
    {
        using namespace EBMDS;
        Active.SetNum(Count);
        Proxies.SetNum(BatchCount);
        TMap<FName, int32> ByTag;
        for (int32 I = 0; I < BatchCount; ++I)
            ByTag.Add(FName(Catalog::Items[I].Tag), I);
        if (ByTag.Num() != BatchCount ||
            !EBMDayNight::ReadRoom("ebm_night=public.meridianfuture", Schedule)) return false;
        int32 Seen = 0;
        for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
        {
            if (!It->ActorHasTag(TEXT("EBM_DS_PROXY"))) continue;
            if (It->GetLevel() != World.PersistentLevel || It->GetActorEnableCollision() ||
                !It->ActorHasTag(FName(Catalog::PlanTag))) return false;
            int32 Slot = INDEX_NONE;
            for (const FName Tag : It->Tags)
                if (const int32* Id = ByTag.Find(Tag))
                {
                    if (Slot != INDEX_NONE) return false;
                    Slot = *Id;
                }
            if (Slot == INDEX_NONE || Proxies[Slot].IsValid()) return false;
            const FBatch& B = Catalog::Items[Slot];
            auto* Mesh = It->GetStaticMeshComponent();
            if (!Mesh || !Mesh->GetStaticMesh() || !Mesh->IsRegistered() ||
                Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision ||
                !Mesh->GetStaticMesh()->GetPathName().Equals(B.Low, ESearchCase::CaseSensitive) ||
                !It->GetActorLocation().Equals(FVector(B.X, B.Y, B.Z), .6)) return false;
            Proxies[Slot] = Mesh;
            ++Seen;
        }
        if (Seen != BatchCount) return false;
        // A cold process can still preload art through a CDO, manager rule or
        // synchronous gameplay cache outside the persistent map's hard graph.
        // Do not charge that memory twice or hide the unexpected resident.
        int32 Preloaded = 0;
        for (const FBatch& Batch : Catalog::Items)
            if (FSoftObjectPath(FString(Batch.High)).ResolveObject())
            {
                if (++Preloaded <= 6)
                    UE_LOG(LogEBMDistrict, Warning, TEXT("DS preloaded batch=%s"), Batch.Tag);
            }
        if (Preloaded)
        {
            UE_LOG(LogEBMDistrict, Error, TEXT("DS invalid initial residency count=%d"), Preloaded);
            return false;
        }
        bProfile = FParse::Param(FCommandLine::Get(), TEXT("EBMStreamStats"));
        bProxyOnly = FParse::Param(FCommandLine::Get(), TEXT("EBMStreamProxiesOnly"));
        bRequestGC = FParse::Param(FCommandLine::Get(), TEXT("EBMStreamReclaim"));
        UE_LOG(LogEBMDistrict, Display, TEXT("DS bound map=%s tier=%s cells=%d proxies=%d plan=%s mode=%s"),
               Catalog::Map, Catalog::IsPhone ? TEXT("phone") : TEXT("desktop"),
               Count, Seen, Catalog::PlanTag, bProxyOnly ? TEXT("baseline") : TEXT("stream"));
        return true;
    }

    void ShowProxy(int32 I, bool bShow)
    {
        const EBMDS::FCell& C = EBMDS::Catalog::Cells[I];
        for (int32 N = C.First; N < C.First + C.Count; ++N)
            if (auto* Mesh = Proxies[N].Get()) Mesh->SetVisibility(bShow);
    }

    void ClockSample(UWorld& W, double Now)
    {
        if (Now < NextClock) return;
        NextClock = Now + (EBMDS::Catalog::IsPhone ? 1. : .4);
        if (!Clock.IsValid() || !Clock->IsActorTickEnabled() || Now >= NextOwnerCheck)
        {
            NextOwnerCheck = Now + 3.;
            Clock = EBMDS::FindClock(W);
            if (!Clock.IsValid())
            {
                NextClock = Now + 3.;
                if (bProfile) UE_LOG(LogEBMDistrict, Warning, TEXT("DS waiting for one active clock"));
            }
        }
        if (!Clock.IsValid()) return;
        const float Value = static_cast<float>(EBMDayNight::Window(Schedule, Clock->GetHour()));
        if (FMath::Abs(Value - WindowLevel) < .0001f) return;
        WindowLevel = Value;
        for (auto& S : Active)
            for (const auto& Ref : S.Materials)
                if (auto* MID = Ref.Get()) MID->SetScalarParameterValue(TEXT("EBM_Night"), Value);
    }

    static bool Drawable(ULevel* Level)
    {
        if (!Level) return false;
        for (AActor* Actor : Level->Actors)
        {
            auto* Art = Cast<AStaticMeshActor>(Actor);
            if (!Art || !Art->ActorHasTag(TEXT("EBM_DS_DETAIL"))) continue;
            const auto* Part = Art->GetStaticMeshComponent();
            UStaticMesh* Mesh = Part ? Part->GetStaticMesh() : nullptr;
            if (!Part || !Part->IsRegistered() || !Mesh) return false;
#if WITH_EDITOR
            if (Mesh->IsCompiling()) return false;
#endif
            if (!Mesh->HasValidRenderData(false, 0)) return false;
        }
        return true;
    }

    bool Accept(int32 I, ULevel* Level, double Now)
    {
        using namespace EBMDS;
        FResident& S = Active[I];
        const FCell& C = Catalog::Cells[I];
        if (!Level || Level->GetPackage()->GetFName() != FName(C.Package)) return false;
        S.Scene = Level;
        TArray<UStaticMeshComponent*, TInlineAllocator<16>> Ready;
        TSet<FName> Seen;
        for (AActor* Actor : Level->Actors)
        {
            if (!IsValid(Actor)) continue;
            if (!Actor->ActorHasTag(TEXT("EBM_DS_DETAIL")))
            {
                // A packaged blank map can have WorldSettings, a brush or a
                // level script. The authoring audit excludes all placed owners.
                if (Actor->IsA<AStaticMeshActor>() || Actor->IsA<AEBMDayNightCycle>() ||
                    Actor->IsA<APawn>() || Actor->ActorHasTag(TEXT("EBM_FUTURE_BEAMS"))) return false;
                continue;
            }
            auto* Art = Cast<AStaticMeshActor>(Actor);
            if (!Art || Art->GetLevel() != Level || Art->GetActorEnableCollision() ||
                !Art->ActorHasTag(FName(Catalog::PlanTag))) return false;
            UStaticMeshComponent* Mesh = Art->GetStaticMeshComponent();
            if (!Mesh || !Mesh->IsRegistered() || !Mesh->GetStaticMesh() ||
                Mesh->GetCollisionEnabled() != ECollisionEnabled::NoCollision) return false;
            int32 Owner = INDEX_NONE;
            for (int32 N = C.First; N < C.First + C.Count; ++N)
            {
                const FName Tag(Catalog::Items[N].Tag);
                if (!Art->ActorHasTag(Tag)) continue;
                if (Owner != INDEX_NONE || Seen.Contains(Tag)) return false;
                Seen.Add(Tag);
                Owner = N;
            }
            if (Owner == INDEX_NONE) return false;
            const FBatch& B = Catalog::Items[Owner];
            if (!Proxies[Owner].IsValid() ||
                !Mesh->GetStaticMesh()->GetPathName().Equals(B.High, ESearchCase::CaseSensitive) ||
                !Art->GetActorLocation().Equals(FVector(B.X, B.Y, B.Z), .6) ||
                !Art->GetActorRotation().Equals(FRotator(0., -90., 0.), .01) ||
                !Art->GetActorScale3D().Equals(FVector::OneVector, .001)) return false;
            Ready.Add(Mesh);
            S.Witnesses.Emplace(Actor);
            S.Witnesses.Emplace(Mesh->GetStaticMesh());
        }
        if (Ready.Num() != C.Count) return false;
        for (auto* Mesh : Ready)
        {
            UMaterialInterface* Surface = Mesh->GetMaterial(0);
            float Baseline = 0.f;
            if (!Surface) return false;
            const FName Parameter(TEXT("EBM_Night"));
            if (!Surface->GetScalarParameterValue(FHashedMaterialParameterInfo(Parameter), Baseline, false) ||
                Baseline != 0.f) continue;
            if (auto* MID = Mesh->CreateDynamicMaterialInstance(0))
            {
                MID->SetScalarParameterValue(TEXT("EBM_Night"), WindowLevel);
                S.Materials.Emplace(MID);
                S.Witnesses.Emplace(MID);
            }
            else return false;
        }
        for (auto* Mesh : Ready) Mesh->SetVisibility(true);
        ShowProxy(I, false);
        S.Phase = EPhase::Visible;
        const double Latency = Now - S.Since;
        WorstLatency = FMath::Max(WorstLatency, Latency);
        ++Accepted;
        if (bProfile)
            UE_LOG(LogEBMDistrict, Display, TEXT("DS shown key=%s load_ms=%.1f instances=%d"),
                   C.Key, Latency * 1000., C.Count);
        return true;
    }

    void Retire(int32 I, double Now, bool bFault)
    {
        using namespace EBMDS;
        FResident& S = Active[I];
        ShowProxy(I, true);
        if (S.Phase == EPhase::Draining) return;
        if (auto* L = S.Stream.Get())
        {
            if (ULevel* Level = L->GetLoadedLevel())
            {
                S.Scene = Level;
                for (AActor* Actor : Level->Actors)
                    if (IsValid(Actor) && Actor->ActorHasTag(TEXT("EBM_DS_DETAIL")))
                        Actor->SetActorHiddenInGame(true);
            }
            L->SetShouldBeVisible(false);
            L->SetShouldBeLoaded(false);
            L->SetIsRequestingUnloadAndRemoval(true);
        }
        S.Materials.Reset();
        S.Phase = EPhase::Draining;
        S.Since = Now;
        S.bFault = bFault;
        if (bFault)
        {
            ++Failed;
            UE_LOG(LogEBMDistrict, Warning, TEXT("DS quarantined key=%s proxy retained"), Catalog::Cells[I].Key);
        }
    }

    bool Reclaimed(int32 I) const
    {
        using namespace EBMDS;
        const FResident& S = Active[I];
        // Count the entire reservation until GC invalidates the object index
        // and serial, even for already unregistered or garbage-marked objects.
        if (S.Stream.IsValid(true, true) || S.Scene.IsValid(true, true)) return false;
        for (const auto& Weak : S.Witnesses)
            if (Weak.IsValid(true, true)) return false;
        const FCell& C = Catalog::Cells[I];
        for (int32 N = C.First; N < C.First + C.Count; ++N)
        {
            // ResolveObject never loads a package. Catch a mesh pinned outside
            // this level, including loads cancelled before the visible phase.
            if (FSoftObjectPath(FString(Catalog::Items[N].High)).ResolveObject()) return false;
        }
        return true;
    }

    void Poll(UWorld& W, double Now)
    {
        using namespace EBMDS;
        bool bWaiting = false;
        for (int32 I = 0; I < Count; ++I)
        {
            FResident& S = Active[I];
            if (!S.Charged()) continue;
            ULevelStreamingDynamic* L = S.Stream.Get();
            if (S.Phase == EPhase::Loading)
            {
                if (!L || L->GetLevelStreamingState() == ELevelStreamingState::FailedToLoad ||
                    Now - S.Since > 30.) Retire(I, Now, true);
                else if (L->IsLevelVisible())
                {
                    if (!S.bWanted) Retire(I, Now, false);
                    else if (!S.bRenderReady) S.bRenderReady = Drawable(L->GetLoadedLevel());
                    else if (!Accept(I, L->GetLoadedLevel(), Now)) Retire(I, Now, true);
                }
            }
            else if (S.Phase == EPhase::Visible)
            {
                if (!L || !L->IsLevelVisible() || !S.Scene.IsValid()) Retire(I, Now, true);
            }
            else if (Reclaimed(I))
            {
                ++Retired;
                if (bProfile)
                    UE_LOG(LogEBMDistrict, Display, TEXT("DS released key=%s after_ms=%.1f"),
                           Catalog::Cells[I].Key, 1000. * (Now - S.Since));
                const bool bLost = S.bFault;
                S = FResident();
                if (bLost) S.Phase = EPhase::Rejected;
            }
            else
            {
                bWaiting |= Now - S.Since > 3.;
                if (Now - S.Since > 45. && !S.bWarned)
                {
                    S.bWarned = true;
                    UE_LOG(LogEBMDistrict, Warning, TEXT("DS still charged key=%s weak=%d check ReferenceChainSearch and GC"),
                           Catalog::Cells[I].Key, S.Witnesses.Num());
                }
            }
        }
        // A measured GC backlog, pressure or a stalled arrival may request the next
        // ordinary collection. Never flush streaming, block for a package
        // or issue a full purge on a movement/arrival path.
        const bool bStalledArrival = AtlasAction && Now + 7. >= AtlasDeadline;
        if (bWaiting && (bRequestGC || bStalledArrival || bPressure || bAdmissionBlocked) &&
            Now >= NextGC && GEngine && !W.bIsTearingDown)
        {
            NextGC = Now + 20.;
            GEngine->ForceGarbageCollection(false);
        }
    }

    void Load(UWorld& W, int32 I, double Now)
    {
        using namespace EBMDS;
        const FCell& C = Catalog::Cells[I];
        FResident& S = Active[I];
        if (!SourceSize(C.Package, C.MapBytes))
        {
            S.Phase = EPhase::Rejected;
            ++Failed;
            UE_LOG(LogEBMDistrict, Warning, TEXT("DS missing or stale %s"), C.Key);
            return;
        }
        // Exactly one stream per catalog entry, identity transform. No
        // synchronous LoadObject, hard UWorld pointer or per-load map clone.
        ULevelStreamingDynamic* Stream = NewObject<ULevelStreamingDynamic>(&W, NAME_None, RF_Transient);
        if (!Stream) return;
        Stream->SetWorldAssetByPackageName(FName(C.Package));
        Stream->SetShouldBeLoaded(true);
        Stream->SetShouldBeVisible(true);
        Stream->bShouldBlockOnLoad = false;
        S.Stream = Stream;
        S.Phase = EPhase::Loading;
        S.Since = Now;
        W.AddStreamingLevel(Stream);
        if (bProfile) UE_LOG(LogEBMDistrict, Display, TEXT("DS request key=%s estimated_bytes=%lld"), C.Key, C.Bytes);
    }

    EBMDS::FObserver Observe(UWorld& W, double Now)
    {
        using namespace EBMDS;
        FObserver O;
        auto* PC = W.GetFirstPlayerController();
        if (!PC || !PC->IsLocalController()) return O;
        AActor* Body = PC->GetPawn();
        AActor* ViewTarget = PC->GetViewTarget();
        if (!IsValid(Body)) Body = ViewTarget;
        if (!IsValid(Body)) return O;
        // A transport can disable CharacterMovement or leave an attached
        // pawn's velocity at zero. Follow the physical root and sample deltas.
        AActor* Root = Body;
        for (int32 Depth = 0; Depth < 8; ++Depth)
        {
            AActor* Parent = Root->GetAttachParentActor();
            if (!IsValid(Parent) || Parent == Root) break;
            Root = Parent;
        }
        FVector Eye;
        FRotator Aim;
        PC->GetPlayerViewPoint(Eye, Aim);
        if (Eye.ContainsNaN() || Aim.ContainsNaN() || Root->GetActorLocation().ContainsNaN()) return O;
        // A taxi moves its Hull under a stationary network actor. The pawn
        // is attached to the seat and is the authoritative passenger position.
        O.Position = Ground(Body->GetActorLocation());
        if (O.Position.ContainsNaN()) return FObserver();
        O.Camera = Ground(Eye);
        O.Zoom = FMath::Min(90000., FVector::Dist(Eye, Body->GetActorLocation()));
        O.Look = O.Camera + Ground(Aim.Vector()) * FMath::Clamp(O.Zoom, 4500., 21000.);
        O.Velocity = Ground(Root->GetVelocity());
        if (O.Velocity.ContainsNaN()) O.Velocity = FVector2D::ZeroVector;
        const double Dt = Now - LastSample;
        if (Track.Get() == Root && Dt > .005 && Dt < .75)
        {
            const FVector2D Measured = (O.Position - Previous) / Dt;
            // A teleport discontinuity never creates a line of speculative loads.
            if (Measured.SizeSquared() < 90000. * 90000. &&
                Measured.SizeSquared() > O.Velocity.SizeSquared()) O.Velocity = Measured;
        }
        if (IsValid(ViewTarget) && PreviousTarget.Get() == ViewTarget && Dt > .005 && Dt < .75)
        {
            const FVector2D ViewSpeed = (O.Camera - PreviousView) / Dt;
            if (ViewSpeed.SizeSquared() < 90000.*90000.) O.ViewMotion = ViewSpeed;
        }
        PreviousTarget = ViewTarget;
        PreviousView = O.Camera;
        if (IsValid(ViewTarget) && ViewTarget != Body && ViewTarget != Root)
        {
            const FVector2D TargetVelocity = Ground(ViewTarget->GetVelocity());
            if (!TargetVelocity.ContainsNaN() && TargetVelocity.SizeSquared() > O.Velocity.SizeSquared())
                O.Velocity = TargetVelocity;
        }
        Track = Root;
        LastSample = Now;
        Previous = O.Position;
        O.bValid = true;
        return O;
    }

    void Plan(UWorld& W, double Now)
    {
        using namespace EBMDS;
        const auto& Limits = Catalog::Budget;
        if (Now >= NextMemory)
        {
            Memory.Sample();
            NextMemory = Now + .5;
            if (!Memory.RoomFor(0)) ResumeAfter = Now + 5.;
            bPressure = !Memory.RoomFor(0) || Now < ResumeAfter;
        }
        const auto Eye = Observe(W, Now);
        TArray<FChoice, TInlineAllocator<64>> Choices;
        FUse Committed;
        int32 Pending = 0, Draining = 0, Shown = 0;
        int64 PendingBytes = 0;
        for (int32 I = 0; I < Count; ++I)
        {
            FResident& S = Active[I];
            S.bWanted = false;
            const FCell& C = Catalog::Cells[I];
            if (S.Charged()) Committed.Include(C);
            if (S.Phase == EPhase::Loading) { ++Pending; PendingBytes += C.Bytes; }
            if (S.Phase == EPhase::Visible) ++Shown;
            if (S.Phase == EPhase::Draining) { ++Draining; continue; }
            if (bProxyOnly || S.Phase == EPhase::Rejected || bPressure || !Clock.IsValid()) continue;
            const double Score = Rank(C, Limits, Eye, Hints, IntentCount, Now, S.Charged(), S.Near);
            if (Score < 1.e11) Choices.Add(FChoice{I, Score});
        }
        Choices.Sort([](const FChoice& A, const FChoice& B)
        {
            return A.Score == B.Score ? A.Index < B.Index : A.Score < B.Score;
        });
        FUse Wanted;
        for (const FChoice& Choice : Choices)
        {
            const FCell& C = Catalog::Cells[Choice.Index];
            if (!Wanted.Fits(C, Limits)) continue;
            Active[Choice.Index].bWanted = true;
            Wanted.Include(C);
        }
        for (int32 I = 0; I < Count; ++I)
        {
            FResident& S = Active[I];
            if (S.Phase == EPhase::Visible && !S.bWanted) Retire(I, Now, false);
            // Let in-flight requests finish under their reservation. Poll
            // discards an obsolete load without ever suppressing its proxy.
        }
        for (const FChoice& Choice : Choices)
        {
            if (Pending >= Limits.Parallel) break;
            FResident& S = Active[Choice.Index];
            const FCell& C = Catalog::Cells[Choice.Index];
            if (!S.bWanted || S.Phase != EPhase::Cold || !Committed.Fits(C, Limits) ||
                !Memory.RoomFor(PendingBytes + C.Bytes)) continue;
            Load(W, Choice.Index, Now);
            if (S.Phase == EPhase::Loading)
            {
                Committed.Include(C);
                PendingBytes += C.Bytes;
                ++Pending;
            }
        }
        // Otherwise a full budget of invisible, already detached cells can
        // force the player to wait an entire platform GC interval at a border.
        bAdmissionBlocked = false;
        if (Draining && Pending < Limits.Parallel)
            for (const FChoice& Choice : Choices)
            {
                const FResident& S = Active[Choice.Index];
                if (S.bWanted && S.Phase == EPhase::Cold && !Committed.Fits(Catalog::Cells[Choice.Index], Limits))
                {
                    bAdmissionBlocked = true;
                    break;
                }
            }
        PeakCharge = FMath::Max(PeakCharge, Committed.Bytes);
        if (bProfile && Now >= NextReport)
        {
            NextReport = Now + 2.;
            if (FrameMs.Num() > 1)
            {
                double ElapsedMs = 0.;
                for (float Ms : FrameMs) ElapsedMs += Ms;
                FrameMs.Sort();
                const int32 P95 = FMath::Clamp(FMath::CeilToInt(FrameMs.Num() * .95) - 1, 0, FrameMs.Num()-1);
                UE_LOG(LogEBMDistrict, Display,
                    TEXT("DS frames count=%d wall_p50=%.2f wall_p95=%.2f wall_max=%.2f window_ms=%.2f"),
                    FrameMs.Num(), FrameMs[FrameMs.Num()/2], FrameMs[P95], FrameMs.Last(), ElapsedMs);
            }
            FrameMs.Reset();
            UE_LOG(LogEBMDistrict, Display,
                TEXT("DS budget shown=%d pending=%d draining=%d charged=%d estimate=%lld peak_estimate=%lld triangles=%d accepted=%d released=%d errors=%d max_ms=%.1f resident_mib=%lld used_virtual_mib=%lld process_peak_ram_mib=%lld process_peak_virtual_mib=%lld available_ram_mib=%lld available_commit_mib=%lld pressure=%d"),
                Shown, Pending, Draining, Committed.Levels, Committed.Bytes, PeakCharge, Committed.Triangles,
                Accepted, Retired, Failed, WorstLatency * 1000., Memory.Physical / MiB, Memory.Virtual / MiB,
                Memory.PeakPhysical / MiB, Memory.PeakVirtual / MiB, Memory.FreePhysical / MiB,
                Memory.FreeCommit < 0 ? -1LL : Memory.FreeCommit / MiB, int32(bPressure));
        }
    }

    void Hint(FVector2D XY, EBMDS::EIntent Intent, bool bRequired)
    {
        const int32 Index = static_cast<int32>(Intent);
        if (!bValid || bProxyOnly || Index >= EBMDS::IntentCount || XY.ContainsNaN()) return;
        const double Wait = Intent == EBMDS::EIntent::Stretch ? 1.5 :
                            (Intent == EBMDS::EIntent::Route ? 1.2 : 12.);
        const bool bChanged = (Hints[Index].XY - XY).SizeSquared() > 1000.*1000. ||
                              (bRequired && !Hints[Index].bRequired);
        const bool bKeep = Hints[Index].bRequired && Hints[Index].Until > FPlatformTime::Seconds() &&
                           (XY - Hints[Index].XY).SizeSquared() < FMath::Square(EBMDS::Catalog::Budget.Landing);
        Hints[Index] = EBMDS::FHint{XY, FPlatformTime::Seconds() + Wait, bRequired || bKeep};
        if (bChanged) Next = FMath::Min(Next, FPlatformTime::Seconds() + .04);
    }

    void CheckPin(double Now)
    {
        using namespace EBMDS;
        if (!AtlasAction) return;
        const int32 Slot = static_cast<int32>(EIntent::Atlas);
        auto Action = MoveTemp(AtlasAction);
        AtlasAction = nullptr;
        if (!Action(EAtlasState::Check)) { Hints[Slot] = FHint(); return; }
        if (Now >= AtlasDeadline)
        {
            Hints[Slot] = FHint();
            Action(EAtlasState::Expired);
        }
        else if (CanEnter(Hints[Slot].XY))
        {
            // Clear before dispatch. The real controller handles any renewed
            // floor refusal and is the only owner allowed to teleport.
            Action(EAtlasState::Ready);
        }
        else AtlasAction = MoveTemp(Action);
    }

    bool CanEnter(const FVector2D& XY) const
    {
        using namespace EBMDS;
        if (!bValid || XY.ContainsNaN()) return false;
        for (int32 I = 0; I < Count; ++I)
        {
            if (Catalog::Cells[I].Distance(XY) > Catalog::Budget.Landing) continue;
            const FResident& S = Active[I];
            if (S.Phase != EPhase::Visible || !S.Scene.IsValid() ||
                !S.Stream.IsValid() || !S.Stream->IsLevelVisible()) return false;
        }
        return true;
    }
};

void UEBMDistrictStreamSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    if (!EBMDS::Pilot(&InWorld)) return;
    Data = MakeShared<FEBMDistrictRun>();
    Data->bValid = Data->Bind(InWorld);
    if (!Data->bValid)
    {
        UE_LOG(LogEBMDistrict, Error, TEXT("DS invalid proxy ledger. Keep persistent world. Services closed."));
        return;
    }
    // Platform notifications can arrive outside game tick. Never touch a
    // world, allocate a package or issue a synchronous purge in the callback.
    ResourceWarning = FCoreDelegates::ApplicationShouldUnloadResourcesDelegate.AddLambda(
        [Signal = Data->Trim]() { Signal->store(true, std::memory_order_relaxed); });
    Added = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UEBMDistrictStreamSubsystem::LevelAdded);
    Removed = FWorldDelegates::LevelRemovedFromWorld.AddUObject(this, &UEBMDistrictStreamSubsystem::LevelRemoved);
}

void UEBMDistrictStreamSubsystem::LevelAdded(ULevel* Level, UWorld* World)
{
    if (World != GetWorld() || !Level || !Data || !Data->bValid) return;
    // Registration and render visibility can occur in different frames.
    // Poll checks both before swapping meshes.
    Data->Next = 0.;
}

void UEBMDistrictStreamSubsystem::LevelRemoved(ULevel* Level, UWorld* World)
{
    if (World != GetWorld() || !Data || !Data->bValid) return;
    for (int32 I = 0; I < Data->Active.Num(); ++I)
    {
        auto& S = Data->Active[I];
        if (S.Charged() && (!Level || S.Scene.Get() == Level))
        {
            Data->ShowProxy(I, true);
            S.Materials.Reset();
        }
    }
    Data->Next = 0.;
}

void UEBMDistrictStreamSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!Data || !Data->bValid) return;
    UWorld* W = GetWorld();
    const double Now = FPlatformTime::Seconds();
    if (!W || W->bIsTearingDown) return;
    if (Data->bProfile)
    {
        if (!W->IsPaused() && Data->PreviousTick > 0. && Data->FrameMs.Num() < 2048)
            Data->FrameMs.Add(static_cast<float>((Now - Data->PreviousTick) * 1000.));
        Data->PreviousTick = W->IsPaused() ? 0. : Now;
    }
    if (Data->Trim->exchange(false, std::memory_order_relaxed))
    {
        Data->ResumeAfter = Now + 12.;
        Data->Next = Data->NextMemory = 0.;
        Data->bPressure = true;
        if (Data->AtlasAction) Data->AtlasDeadline = Now;
        UE_LOG(LogEBMDistrict, Warning, TEXT("DS resource_warning returning to resident proxies"));
    }
    if (Now < Data->Next) return;
    Data->Next = Now + (EBMDS::Catalog::IsPhone ? .18 : .09);
    Data->ClockSample(*W, Now);
    Data->Poll(*W, Now);
    Data->Plan(*W, Now);
    Data->CheckPin(Now);
}

TStatId UEBMDistrictStreamSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMDistrictStreamSubsystem, STATGROUP_Tickables);
}

void UEBMDistrictStreamSubsystem::Deinitialize()
{
    if (ResourceWarning.IsValid())
        FCoreDelegates::ApplicationShouldUnloadResourcesDelegate.Remove(ResourceWarning);
    FWorldDelegates::LevelAddedToWorld.Remove(Added);
    FWorldDelegates::LevelRemovedFromWorld.Remove(Removed);
    if (Data && Data->bValid && GetWorld() && !GetWorld()->bIsTearingDown)
        for (int32 I = 0; I < Data->Active.Num(); ++I)
            if (Data->Active[I].Charged()) Data->Retire(I, FPlatformTime::Seconds(), false);
    Data.Reset();
    Super::Deinitialize();
}

namespace EBMDS
{
    static FEBMDistrictRun* Current(UWorld* W)
    {
        auto* Sub = W ? W->GetSubsystem<UEBMDistrictStreamSubsystem>() : nullptr;
        return Sub ? Sub->Run() : nullptr;
    }

    bool Service(const UWorld* W)
    {
        // The original H01 flags alone can never authorize a different map.
        static const bool Approved = Ticket(TEXT("EBMDistrictServices="));
        if (!Approved || !Pilot(W)) return false;
        const auto* Sub = W->GetSubsystem<UEBMDistrictStreamSubsystem>();
        return Sub && Sub->Run() && Sub->Run()->bValid && !Sub->Run()->bProxyOnly;
    }

    void Prime(UWorld* W, FVector2D XY, EIntent Intent)
    {
        if (auto* R = Current(W)) R->Hint(XY, Intent, false);
    }

    void Clear(UWorld* W, EIntent Intent)
    {
        if (static_cast<int32>(Intent) >= IntentCount) return;
        if (auto* R = Current(W))
        {
            R->Hints[static_cast<int32>(Intent)] = FHint();
            if (Intent == EIntent::Atlas) R->AtlasAction = nullptr;
        }
    }

    void AwaitPin(UWorld* W, FVector2D Point, TFunction<bool(EAtlasState)> Callback)
    {
        if (auto* R = Current(W); R && R->bValid && !R->bProxyOnly)
        {
            R->Hint(Point, EIntent::Atlas, true);
            R->AtlasDeadline = FPlatformTime::Seconds() + 11.;
            R->AtlasAction = MoveTemp(Callback);
        }
        else Callback(EAtlasState::Expired);
    }

    bool CanArrive(UWorld* W, FVector2D Destination, EIntent Intent)
    {
        if (!Candidate(W)) return true;
        auto* R = Current(W);
        if (!R || !R->bValid || R->bProxyOnly) return false;
        if (R->bPressure) return false;
        const bool Ready = R->CanEnter(Destination);
        if (Ready)
        {
            // After the handoff the pawn becomes the source. Do not reserve a
            // second mandatory footprint if the next journey starts promptly.
            Clear(W, Intent);
            R->Hint(Destination, Intent, false);
        }
        else R->Hint(Destination, Intent, true);
        return Ready;
    }
}
