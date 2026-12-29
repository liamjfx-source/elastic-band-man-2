#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMCheckpoint.generated.h"

class AEBMNode;
class AEBMCharacter;
namespace EBMGate {struct FDisplay;}

// Attached to the actual selectable node. No new pawn, input, damage,
// currency, respawn, movement, aggro or world-placement authority.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMCheckpoint final : public UActorComponent
{
    GENERATED_BODY()
public:
    UEBMCheckpoint();
    static bool Install(AEBMNode& Node,const FString& MarkerName);
    // Call only inside the existing eligible visible melee hit branch.
    // False means the wind-up has not released. True consumes that normal
    // attack. A sidestep or jump reduces Incoming to zero.
    static bool Release(AEBMCharacter& Hero,AEBMNode& Node,double Now,int32& Incoming);
    virtual void TickComponent(float Delta,ELevelTick Kind,FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    TSharedPtr<EBMGate::FDisplay> Art;
};

