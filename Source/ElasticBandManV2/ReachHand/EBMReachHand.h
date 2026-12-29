#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class AEBMLooseBand;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}

namespace EBMReach
{
struct FWheel
{
    int32 Index=INDEX_NONE;
    FVector Hub=FVector::ZeroVector;
    FVector Normal=FVector::ZeroVector;
};

class FHand
{
    // Only a #118 band or #102 wheel can be selected. No saved references.
    TWeakObjectPtr<AActor> Fixture;
    FGuid Session;
    FVector Origin=FVector::ZeroVector,End=FVector::ZeroVector;
    FVector Wrist=FVector::ZeroVector;
    double Start=-1.,Phase=0.;
    int32 Valve=INDEX_NONE;
    bool bTurned=false,bRight=true;

    bool Still(AEBMCharacter& Hero) const;
    bool Path(AEBMCharacter& Hero,const FVector& Goal,bool Right,bool Ring) const;

public:
    static bool Enabled();
    bool Active() const {return Start>=0.;}
    void Cancel(){*this=FHand{};}
    bool Select(AEBMCharacter& Hero,const FVector& Eye,const FVector& Ray,bool Free);
    void Tick(AEBMCharacter& Hero,bool Free);
    bool Carry(AEBMCharacter& Hero,AEBMLooseBand& Item,FVector& Here) const;
    bool Sample(AEBMCharacter& Hero,USkeletalMeshComponent& Mesh,EBMCoilReach::FFrame& Pose) const;
};
}

