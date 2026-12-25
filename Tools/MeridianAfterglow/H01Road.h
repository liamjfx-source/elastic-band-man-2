#pragma once

#include "H01Night.h"
#include "CollisionQueryParams.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace EBMH01Night
{
    struct FStation
    {
        FVector2D Centre;
        FVector2D Offset;
    };

    inline const TArray<FStation>& Stations()
    {
        static const TArray<FStation> Fixed = []()
        {
            TArray<FStation> Result;
            const auto& Line = Spine();
            double Next = 140.; // inside the first carriageway face, clear of the seam
            for (int32 I = 1; I < Line.Num(); ++I)
            {
                const FVector2D Delta = Line[I] - Line[I - 1];
                const double Length = Delta.Size();
                const FVector2D Tangent = Delta / Length;
                for (; Next <= Length; Next += 1200.)
                {
                    // Stagger the light over opposite lanes. Keep the first
                    // broad light on the centre of the turn into Meridian.
                    const double Side = Result.IsEmpty() ? 0. : ((Result.Num() & 1) ? 150. : -150.);
                    Result.Add(FStation{ Line[I - 1] + Tangent * Next,
                                         FVector2D(-Tangent.Y, Tangent.X) * Side });
                }
                Next -= Length;
            }
            return Result;
        }();
        return Fixed;
    }

    inline bool FindDeck(UWorld& World, const FStation& Site, double& OutZ)
    {
        const FVector From(Site.Centre.X, Site.Centre.Y, 4800.);
        const FVector To(Site.Centre.X, Site.Centre.Y, -3400.);
        APlayerController* PC = World.GetFirstPlayerController();
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMH01Lamp), true,
                                          PC ? PC->GetPawn() : nullptr);
        FHitResult Hit;
        if (!World.LineTraceSingleByProfile(Hit, From, To, TEXT("Pawn"), Query) ||
            Hit.bStartPenetrating || Hit.ImpactNormal.Z < .75 || !Hit.GetActor() ||
            !Hit.GetActor()->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) ||
            !Hit.GetActor()->ActorHasTag(TEXT("EBM_MERIDIAN_ROAD"))) return false;

        const auto* Surface = Cast<UStaticMeshComponent>(Hit.GetComponent());
        if (!Surface || !Surface->GetStaticMesh() ||
            Surface->GetStaticMesh()->GetPathName() !=
            TEXT("/Game/Generated/Meridian/EastReachesM02/Road/SM_Approach_Road.SM_Approach_Road")) return false;
        OutZ = Hit.ImpactPoint.Z;
        return true;
    }

    // Private pool keys above the surveyed range are valid only in this
    // table. No insertion into authored mounts, channels, cells or map data.
    template <class AddChoice>
    inline void Offer(UWorld& World, const FTransform& Frame, const FVector& Eye,
                      int32 FirstKey, double Night, TMap<int32, FVector>& Bound,
                      TMap<int32, double>& Retry, AddChoice&& Add)
    {
        if (Night <= .001) return;
        const FVector View = Frame.TransformPosition(Eye);
        if (!NearLink(View)) return;
        const double Now = World.GetTimeSeconds();
        const auto& Sites = Stations();
        int32 ProbesLeft = 3;
        for (int32 I = 0; I < Sites.Num(); ++I)
        {
            const auto& Site = Sites[I];
            const double Range = I == 0 ? 6400. : 5200.;
            if ((Site.Centre - FVector2D(View.X, View.Y)).SizeSquared() > Range * Range) continue;
            const int32 Key = FirstKey + I;
            const FVector* Mount = Bound.Find(Key);
            if (!Mount)
            {
                if (!ProbesLeft || Now < Retry.FindRef(Key)) continue;
                --ProbesLeft;
                double Z = 0.;
                if (!FindDeck(World, Site, Z))
                {
                    Retry.Add(Key, Now + 2.);
                    continue;
                }
                const FVector2D XY = Site.Centre + Site.Offset;
                const FVector OverLane(XY.X, XY.Y, Z + (I == 0 ? 1500. : 835.));
                Mount = &Bound.Add(Key, Frame.InverseTransformPosition(OverLane));
                Retry.Remove(Key);
            }
            const double Distance = FVector::Dist(Eye, *Mount);
            const double Alpha = Night * EBMDayNight::DistanceWeight(Distance, Range);
            if (Alpha > .001)
                Add(Key, Distance / FMath::Sqrt(Night), static_cast<float>(Alpha * (I == 0 ? 85000. : 16800.)));
        }
    }

    inline void Aim(USpotLightComponent& Beam, const FVector& Local, int32 Station)
    {
        Beam.SetVisibility(false);
        Beam.SetIntensity(0.f);
        Beam.SetRelativeLocation(Local);
        Beam.SetLightColor(Station % 4 == 0 ? FLinearColor(1.f, .84f, .66f) :
                                               FLinearColor(.61f, .88f, 1.f), true);
        Beam.SetAttenuationRadius(Station == 0 ? 3850.f : 2100.f);
        Beam.SetOuterConeAngle(Station == 0 ? 70.f : 64.f);
        Beam.SetInnerConeAngle(Station == 0 ? 55.f : 32.f);
    }
}
