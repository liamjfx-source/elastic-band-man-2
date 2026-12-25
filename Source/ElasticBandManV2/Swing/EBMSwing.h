#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
class UPrimitiveComponent;
class UStaticMeshComponent;

namespace EBMSwing
{
struct FPin
{
    TWeakObjectPtr<UPrimitiveComponent> Support;
    FVector World=FVector::ZeroVector;
    FVector Local=FVector::ZeroVector;
    double Length=0.;
    bool Set(const AEBMCharacter& Hero,const FHitResult& Contact);
    bool Check(const AEBMCharacter& Hero,double Slack=1.) const;
};

// One value member of the actual hero. Never a second movement component.
// Hero.Anchor is always the right hand contact while we own a free grip.
class ELASTICBANDMANV2_API FWeb
{
    FPin Pin[2];
    TWeakObjectPtr<UStaticMeshComponent> Cord[2];
    FVector Start=FVector::ZeroVector,Last=FVector::ZeroVector,Forward=FVector::ZeroVector;
    double Seconds=0.,NextAward=0.;
    int32 Count=0;
    bool Gap(AEBMCharacter& Hero,const FVector& Ray);
    bool Live(const AEBMCharacter& Hero,bool Allowed) const;
    bool Bind(AEBMCharacter& Hero,int32 Hand);
    void Draw(AEBMCharacter& Hero,int32 Hand);
    double Rest(int32 Hand) const;
public:
    static bool Enabled();
    bool Active() const {return Count!=0;}
    double DrawFraction() const {return Count==2?FMath::Clamp(Seconds/.84,0.,1.):0.;}
    bool Twin(FVector& Left) const
    {
        if(Count!=2) return false;
        Left=Pin[1].World;
        return true;
    }
    // Returns true when the action was consumed, including a blocked grip.
    // Only invoke after the existing rooftop owner has declined the hit.
    bool Press(AEBMCharacter& Hero,const FHitResult* Pick,const FVector& Ray,bool Allowed);
    bool Update(AEBMCharacter& Hero,float Dt,bool Allowed);
    bool Release(AEBMCharacter& Hero,bool Allowed);
    void Cancel(AEBMCharacter& Hero);
};
}

