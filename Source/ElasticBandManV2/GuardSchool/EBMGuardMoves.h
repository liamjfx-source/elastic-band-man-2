#pragma once

#include "CoreMinimal.h"
#include "../Checkpoint/CheckpointBody.h"

struct FHitResult;
class AEBMNode;
class AEBMCharacter;

namespace EBMGuardSchool
{
using EBMGate::ERole;
bool Enabled();
bool Record(AEBMCharacter& H,AEBMNode& N,ERole Role,const FGuid& Session);

struct FMove
{
    FVector Scale=FVector::OneVector;
    FGuid Lesson;
    double Wait=-1.;
    bool Running=false;
    bool Narrow=false;
    bool Broad=false;

    // The existing 24-piece mark and its hit test share one local frame.
    void Lock(AEBMCharacter& H,AEBMNode& N,ERole Role,const FHitResult& Floor,
              double Radius,FTransform& Circle);
    bool Same(const AEBMCharacter& H) const;
    bool Miss(const AEBMCharacter& H,const FTransform& Circle,double Radius) const;
    double Delay(double Standard) const;
    double Flinch(double Now) const;
    FVector Swing(const FVector& Spot,double Side,double Wind,bool Left) const;
};
}

