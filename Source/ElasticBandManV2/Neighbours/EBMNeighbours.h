#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMNeighbours.generated.h"

class AEBMCharacter;
namespace EBMNeighbours { struct FStreet; }

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMNeighbours final : public UActorComponent
{
    GENERATED_BODY()
    TSharedPtr<EBMNeighbours::FStreet> Street;
public:
    UEBMNeighbours();
    static void Install(AEBMCharacter& Hero);
    AActor* Person(int32 Index) const;
    void TickComponent(float DeltaSeconds,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

