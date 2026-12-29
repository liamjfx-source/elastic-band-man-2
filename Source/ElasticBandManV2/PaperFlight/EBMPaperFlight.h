#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMPaperFlight.generated.h"

class AEBMCharacter;
class UStaticMesh;
namespace EBMFold { struct FScene; }

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMPaperFlight final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Models;
    TSharedPtr<EBMFold::FScene> Scene;
public:
    UEBMPaperFlight();
    static void Install(AEBMCharacter& Hero);
    // Returns true only for an already supported, visible paper ring.
    bool Ring(int32 Index, FVector& Position) const;
    bool NeedsRelay(int32 Index) const;
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
