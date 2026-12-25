#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}

namespace EBMCoilRoll
{
// Controller supplies its normal on-foot sprint state, after AddMovementInput.
// No key polling, timers, capsule writes or independent movement simulation.
class FRoll
{
    bool bOwns=false,bSprint=false,bManual=false,bLeaving=false,bWasAllowed=false;
    float PriorHalf=0.f,PriorSpeed=0.f;
    double LastTap=-10.,Started=-1.,Angle=0.,NextProbe=0.;
    FVector Last=FVector::ZeroVector;

    bool Gap(AEBMCharacter& Hero,const FVector& Direction) const;
    void Release(AEBMCharacter& Hero);
public:
    static bool Enabled();
    bool Busy() const {return bOwns;}
    bool Leave(AEBMCharacter& Hero);
    void Step(AEBMCharacter& Hero,bool Run,bool Free);
    bool Sample(AEBMCharacter& Hero,USkeletalMeshComponent& Mesh,EBMCoilReach::FFrame& Out) const;
};
}

