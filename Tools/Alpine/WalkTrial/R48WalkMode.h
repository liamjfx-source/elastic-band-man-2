#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "R48WalkMode.generated.h"

struct FR48WalkSession;

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48WalkMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AR48WalkMode();
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    TSharedPtr<FR48WalkSession> Session;
};
