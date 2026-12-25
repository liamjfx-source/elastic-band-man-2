#pragma once
#include "CoreMinimal.h"

class AActor;
class AEBMCharacter;
class AEBMNode;
class UEBMJourney;
class UStaticMeshComponent;

namespace EBMSola
{
bool Enabled();
bool Trained(const UEBMJourney& Run);

// One per Trail Friends guide, independent of which pet is visible. A rest,
// recall, change of friend or trail medal must not recharge the same pulse.
struct FGuard
{
    void Catch(AEBMCharacter& Hero,AEBMNode& Enemy,const UEBMJourney& Run,
               AActor& Drone,UStaticMeshComponent& Body,int32& Incoming);
    FString Describe(const UEBMJourney& Run,double Now) const;
    void Move(UStaticMeshComponent* Fan,int32 Number,AEBMCharacter& Hero,double Now) const;
    void PutAway() { bDraw=false; }
private:
    FGuid Ticket;
    double Last=-20.;
    FVector Origin=FVector::ZeroVector;
    FVector Out=FVector::ForwardVector;
    FVector Centre=FVector::ZeroVector;
    bool bDraw=false;
    double Remaining(const UEBMJourney& Run,double Now) const;
};
}

