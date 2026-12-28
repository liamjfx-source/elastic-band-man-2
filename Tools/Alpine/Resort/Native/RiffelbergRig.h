#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "RiffelbergRide.h"

// Adapter for an opt-in, isolated UE 5.9 vehicle. No world scanning or
// automatic input binding. Do not run the GLB clips and this driver together.
namespace EBMResortQ
{
struct FRig
{
    TWeakObjectPtr<USceneComponent> Floor, Left, Right;
    FVector LeftClosed = FVector::ZeroVector;
    FVector RightClosed = FVector::ZeroVector;
    FVector2D MapOrigin = FVector2D::ZeroVector;
    double MapYaw = 0.;
    // Cabin +X in the direction from Furi to Riffelberg. +Y is the door
    // side. The art is a child of the floor datum, never rescaled in Tick.
    bool Bind(USceneComponent* FloorDatum, USceneComponent* Port, USceneComponent* Starboard,
              const FVector2D& OriginXY, double YawDegrees)
    {
        if (Floor.IsValid() || !IsValid(FloorDatum) || !IsValid(Port) || !IsValid(Starboard) ||
            Port == Starboard || Port->GetAttachParent() != FloorDatum ||
            Starboard->GetAttachParent() != FloorDatum || OriginXY.ContainsNaN() ||
            !FMath::IsFinite(YawDegrees) || !FloorDatum->GetComponentScale().Equals(FVector::OneVector))
            return false;
        for (const USceneComponent* Node : {FloorDatum, Port, Starboard})
        {
            if (!Node->IsRegistered() || Node->Mobility != EComponentMobility::Movable ||
                Node->GetWorld() != FloorDatum->GetWorld()) return false;
        }
        Floor = FloorDatum;
        Left = Port;
        Right = Starboard;
        LeftClosed = Port->GetRelativeLocation();
        RightClosed = Starboard->GetRelativeLocation();
        MapOrigin = OriginXY;
        MapYaw = YawDegrees;
        return true;
    }

    bool Apply(const Trip& Journey) const
    {
        Pose Position;
        USceneComponent* Base = Floor.Get();
        USceneComponent* L = Left.Get();
        USceneComponent* R = Right.Get();
        if (!IsValid(Base) || !IsValid(L) || !IsValid(R) || !Base->IsRegistered() ||
            !L->IsRegistered() || !R->IsRegistered() || L->GetAttachParent() != Base ||
            R->GetAttachParent() != Base || !Journey.Sample(Position)) return false;
        const FRotator Heading(0., MapYaw, 0.);
        const FVector XY = Heading.RotateVector(FVector(Position.East, Position.South, 0.));
        const FVector Target(MapOrigin.X+XY.X, MapOrigin.Y+XY.Y, Position.FloorZ);
        // Travel direction never tips passenger seats to match the cable pitch.
        const FRotator Rotation(0., MapYaw+FMath::RadiansToDegrees(Position.YawRadians), 0.);
        Base->SetWorldLocationAndRotation(Target, Rotation);
        L->SetRelativeLocation(LeftClosed+FVector(Position.LeftX, Position.Outward, 0.));
        R->SetRelativeLocation(RightClosed+FVector(Position.RightX, Position.Outward, 0.));
        return true;
    }

    // Reference transforms on the cushion. The donor's own seated pose
    // and capsule offsets are required. These are never stand-up locations.
    bool Cushion(int SeatIndex, FTransform& Result) const
    {
        const USceneComponent* Base = Floor.Get();
        if (!IsValid(Base) || !Base->IsRegistered() || SeatIndex < 0 || SeatIndex >= Seats) return false;
        const double Side = SeatIndex < 4 ? -1. : 1.;
        const FVector Location(91.*Side, -Side*(-73.5+49.*(SeatIndex%4)), 46.1);
        const FRotator Facing(0., Side < 0. ? 0. : 180., 0.);
        Result = FTransform(Facing, Location)*Base->GetComponentTransform();
        return true;
    }
};
}
