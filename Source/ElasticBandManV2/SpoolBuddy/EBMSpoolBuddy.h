#pragma once

#include "CoreMinimal.h"

class AEBMNode;
class AEBMCharacter;
class USceneComponent;
class UStaticMeshComponent;

namespace EBMBobbin
{
bool Admitted(AEBMNode& N);

// One copy inside #145's existing FDisplay for encounter.spawn. Only the
// visual joints below move. The selectable enemy remains at the native pose.
struct FRobot
{
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
    FTransform Foot[2];
    FTransform From=FTransform::Identity,To=FTransform::Identity;
    FVector Before=FVector::ZeroVector;
    double Started=-1.,Last=-1.;
    int32 Stepping=0;
    bool Loaded=false;
    bool Ready() const;
    bool Fit(AEBMNode& N,USceneComponent& Body);
    void Clear();
    void Rest();
    void Perform(AEBMNode& N,AEBMCharacter* H,const FTransform& Frame,const FVector& Aim,
        bool Alert,bool Left,double Now,double Pull,double Hit,double Recoil,double Flinch,double Wind);
private:
    double Plant(AEBMNode& N,AEBMCharacter* H,const FTransform& Frame,double Now);
};
}

