#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class UPrimitiveComponent;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}

namespace EBMWallSpring
{
// Transient value on the pawn. No input component, actor, tick or save data.
class FSpring
{
    FVector Normal=FVector::ZeroVector;
    FVector Centre=FVector::ZeroVector;
    FVector Contact[2]{FVector::ZeroVector,FVector::ZeroVector};
    TWeakObjectPtr<UPrimitiveComponent> Support;
    double Start=-1.;
    bool bBuffered=false;
    double Pressed=-1.;
    FVector Intent=FVector::ZeroVector;
    bool Push(AEBMCharacter& Hero,double Time);

public:
    static bool Enabled();
    void Clear(){*this=FSpring{};}

    // Call with the current service gate each frame on foot, even if no
    // button is down. Only a true result on the press edge replaces charge.
    bool Update(AEBMCharacter& Hero,bool bFreshJump,bool bFree);

    // Game-thread capture only. No world pointers enter the pose evaluator.
    bool Sample(AEBMCharacter& Hero,USkeletalMeshComponent& Mesh,
                EBMCoilReach::FFrame& Out) const;
};
}

