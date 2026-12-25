#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMCalderwick.generated.h"

class UStaticMesh;
class APlayerController;
class FCalderwickVisit;

/** One placed host for the city. The existing game owns input, the pawn,
 * combat XP, rewards, recovery, equipment, time of day and profile. */
UCLASS()
class ELASTICBANDMANV2_API AEBMCalderwick : public AActor
{
    GENERATED_BODY()
public:
    AEBMCalderwick();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // Call from the existing Use action after its modal/ride guards.
    // False leaves the action entirely with the original handler.
    UFUNCTION(BlueprintCallable, Category="Calderwick")
    static bool TryCityUse(APlayerController* Controller);

    UPROPERTY(EditInstanceOnly, Category="Calderwick")
    bool bDistrictEnabled = false;
    UPROPERTY(EditInstanceOnly, Category="Calderwick")
    bool bReducedEffects = false;
    UPROPERTY(EditInstanceOnly, Category="Calderwick")
    FString DistrictData;
    UPROPERTY(EditInstanceOnly, Category="Calderwick")
    TArray<FString> PartNames;
    UPROPERTY(EditInstanceOnly, Category="Calderwick")
    TArray<TObjectPtr<UStaticMesh>> Parts;
private:
    TSharedPtr<FCalderwickVisit> Visit;
};
