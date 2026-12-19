#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EBMWoodlandGameMode.generated.h"

class AEBMCharacter;
class ATargetPoint;

// Only explicitly generated playable-candidate maps use this mode.
// It never calls the original prototype's actor-generation code.
UCLASS()
class ELASTICBANDMANV2_API AEBMWoodlandGameMode : public AGameModeBase {
    GENERATED_BODY()
public:
    AEBMWoodlandGameMode();
    virtual void StartPlay() override;
    bool TryRecover(AEBMCharacter* Player) const;
private:
    UPROPERTY() TObjectPtr<ATargetPoint> HospitalRecovery;
};
