#pragma once
#include "EBMLoopShape.h"
#include "../CombatKit/EBMCombatKit.h"

class AEBMNode;
class AEBMCharacter;
class USkeletalMeshComponent;

namespace EBMLoopFlight
{
struct FShot
{
    EBMKit::ELauncher Style=EBMKit::ELauncher::Standard;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<AEBMNode> Target;
    FGuid Session;
    FVector Origin=FVector::ZeroVector,Mark=FVector::ZeroVector;
    FVector Aim=FVector::ForwardVector,Right=FVector::RightVector,Up=FVector::UpVector;
    FVector End=FVector::ZeroVector,Last=FVector::ZeroVector;
    FRing Drawn;
    double Start=0.,Duration=0.,Snap=0.,Arrive=0.,Finish=0.;
    bool bHit=false,bCritical=false,bSpecial=false,bSession=false,bReleased=false,bSimple=false;

    const TCHAR* Model() const;
    bool Begin(AEBMCharacter& Hero,const EBMCombat::Strike& Outcome,EBMKit::ELauncher Kind);
    bool Frame(AEBMCharacter& Hero,FDisplay& Out);
    bool Palms(AEBMCharacter& Hero,double Age,FRing& R) const;
    bool Path(AEBMCharacter& Hero,double Age,FRing& R);
    void FinishAt(double Age,FDisplay& Out) const;
};
}

