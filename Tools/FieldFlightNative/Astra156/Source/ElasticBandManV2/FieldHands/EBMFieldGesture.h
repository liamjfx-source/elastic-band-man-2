#pragma once
#include "EBMFieldHands.h"
#include "../EBMWorld.h"
#include "../CoilStretch/CoilStretchPose.h"

namespace EBMFieldHands
{
enum class ETask : uint8 { Pull, Scoop, Sort, Chop, Sift, Retrieve, Mill, Assemble };

struct FGesture
{
    ETask Task=ETask::Pull;
    FVector Origin=FVector::ZeroVector,Spot=FVector::ZeroVector;
    double Start=0.,Duration=.8;
    FGuid Session;
    TWeakObjectPtr<AEBMNode> Source;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    FName Wrist[2],Fingers[2];
    double Distance[2]{};
    double Blend=0.;
    FVector Along=FVector::ForwardVector,Up=FVector::UpVector;
    uint64 Frame=MAX_uint64;
    bool bSession=false;

    bool Prepare(AEBMCharacter& H,const AEBMNode* Node,bool Bench);
    bool Sample(AEBMCharacter& H,EBMCoilReach::FFrame& Out);
    bool Present(AEBMCharacter& H,UStaticMeshComponent& Prop) const;
    bool Current(AEBMCharacter& H) const;
    const TCHAR* Model() const;
};

bool Enabled();
}

