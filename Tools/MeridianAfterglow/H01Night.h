#pragma once

#include "CoreMinimal.h"
#include "../Environment/EBMDayNightCycle.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

namespace EBMH01Night
{
    // H01 is the only surveyed host. No effect on standalone travel maps,
    // older map revisions, mobile, dedicated servers or a stopped clock.
    inline bool Enabled(UWorld* World)
    {
#if PLATFORM_WINDOWS
        static const bool Legacy = FParse::Param(FCommandLine::Get(), TEXT("EBMH01LegacyNight"));
        return !Legacy && World && World->IsGameWorld() && World->GetNetMode() != NM_DedicatedServer
            && World->GetPackage()->GetName() == TEXT("/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/HostileReach/DT/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityFWaitingRoom_Meridian_EastReachesM02_P02_H01");
#else
        return false;
#endif
    }

    inline double Blend(double Hour)
    {
        if (!FMath::IsFinite(Hour)) return 0.;
        return EBMDayNight::Smooth(4.55, 5.95, FMath::Abs(EBMDayNight::Wrap(Hour) - 12.));
    }

    // The camera can arrive before the lamp owner ticks. Read the active
    // native cycle without deriving a second time of day from the sun.
    inline double CameraNight(UWorld* World)
    {
        if (!World) return 0.;
        static bool Supported = false;
        static TWeakObjectPtr<AEBMDayNightCycle> LocalCycle;
        static TWeakObjectPtr<UWorld> LastWorld;
        static double NextSearch = 0.;
        const double Now = World->GetTimeSeconds();
        if (LastWorld.Get() != World)
        {
            LocalCycle.Reset();
            LastWorld = World;
            Supported = Enabled(World);
            NextSearch = 0.;
        }
        if (!Supported) return 0.;
        if (LocalCycle.IsValid() && !LocalCycle->IsActorTickEnabled()) LocalCycle.Reset();
        if (!LocalCycle.IsValid() && Now >= NextSearch)
        {
            NextSearch = Now + 2.;
            for (TActorIterator<AEBMDayNightCycle> It(World); It; ++It)
            {
                if (It->IsActorTickEnabled()) { LocalCycle = *It; break; }
            }
        }
        return LocalCycle.IsValid() ? Blend(LocalCycle->GetHour()) : 0.;
    }

    inline bool NearLink(const FVector& P)
    {
        return P.X >= 126000. && P.X <= 142000. && P.Y >= -34000. &&
               P.Y <= 26000. && P.Z >= -220. && P.Z <= 6000.;
    }

    inline const TArray<FVector2D>& Spine()
    {
        static const TArray<FVector2D> Survey = {
#include "H01Spine.inl"
        };
        return Survey;
    }

    // Keep the old junction and both footways in the bright part of the
    // corridor. Do not expand map identity, shop checks or travel gates.
    inline float LinkWeight(const FVector& P)
    {
        if (!NearLink(P)) return 0.f;
        const FVector2D XY(P.X, P.Y);
        const auto& Line = Spine();
        double BestSq = 5800. * 5800.;
        for (int32 I = 1; I < Line.Num(); ++I)
        {
            const FVector2D A = Line[I - 1], D = Line[I] - A;
            const double T = FMath::Clamp(FVector2D::DotProduct(XY - A, D) / D.SizeSquared(), 0., 1.);
            BestSq = FMath::Min(BestSq, (XY - A - D * T).SizeSquared());
        }
        return static_cast<float>(1. - EBMDayNight::Smooth(2900., 5800., FMath::Sqrt(BestSq)));
    }
}
