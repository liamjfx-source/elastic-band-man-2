#pragma once
#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "EBMSnowBoard.generated.h"

// The first of the existing twelve parts owns the sole post-pose callback.
// Removed with the board. No timer, per-bone polling or extra scene component.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMSnowBoard final : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    UEBMSnowBoard();
    void Follow(UActorComponent& Source,FSimpleDelegate AfterPose);
    void StopFollowing();
    virtual void TickComponent(float Dt,ELevelTick Kind,FActorComponentTickFunction* Tick) override;

private:
    TWeakObjectPtr<UActorComponent> Body;
    FSimpleDelegate UpdateParts;
};

