#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "R48SiteMode.generated.h"

struct FR48SiteSession;

// Only compiled into an independent QA copy by Measure-R48Runtime.ps1.
UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48SiteMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AR48SiteMode();
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    TSharedPtr<FR48SiteSession> Survey;
};
