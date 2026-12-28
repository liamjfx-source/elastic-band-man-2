#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "R48AccessMode.generated.h"

struct FR48AccessSession;

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48AccessMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AR48AccessMode();
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    TSharedPtr<FR48AccessSession> Survey;
};
