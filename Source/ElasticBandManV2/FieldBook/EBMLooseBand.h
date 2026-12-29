#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMLooseBand.generated.h"

class AEBMCharacter;
class AEBMNode;
class UInstancedStaticMeshComponent;

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AEBMLooseBand final : public AActor
{
    GENERATED_BODY()
public:
    AEBMLooseBand();
    static void Drop(AEBMCharacter& Player,AEBMNode& Source,const FGuid& Session);
    void Tick(float DeltaSeconds) override;

private:
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Loop;
    FGuid Origin;
    FVector Rest=FVector::ZeroVector;
    double Age=0.;
    bool bSpent=false;
};

