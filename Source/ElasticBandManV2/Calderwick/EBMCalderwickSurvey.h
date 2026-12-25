#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMCalderwickSurvey.generated.h"

// Opt-in, development-only runtime geography capture. No world mutation,
// forced travel, automatic exit, or permanent hook in normal play.
UCLASS()
class ELASTICBANDMANV2_API UEBMCalderwickSurvey : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
private:
    FTimerHandle Capture;
    void Record();
};
