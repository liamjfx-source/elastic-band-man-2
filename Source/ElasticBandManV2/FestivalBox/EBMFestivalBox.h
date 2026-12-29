#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMFestivalBox.generated.h"

class AEBMCharacter;
class UStaticMesh;
namespace EBMFeast { struct FScene; }

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMFestivalBox final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Models;
    TSharedPtr<EBMFeast::FScene> Scene;
public:
    UEBMFestivalBox();
    static void Install(AEBMCharacter& H);
    AActor* Prop(int32 Model) const;
    void TickComponent(float Time,ELevelTick Group,FActorComponentTickFunction* F) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

