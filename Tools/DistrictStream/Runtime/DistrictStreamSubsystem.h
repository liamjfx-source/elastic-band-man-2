#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "DistrictStreamSubsystem.generated.h"

struct FEBMDistrictRun;
class ULevel;

UCLASS()
class ELASTICBANDMANV2_API UEBMDistrictStreamSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickableWhenPaused() const override { return true; }

    FEBMDistrictRun* Run() const { return Data.Get(); }

private:
    TSharedPtr<FEBMDistrictRun> Data;
    FDelegateHandle Added;
    FDelegateHandle Removed;
    FDelegateHandle ResourceWarning;
    void LevelAdded(ULevel* Level, UWorld* World);
    void LevelRemoved(ULevel* Level, UWorld* World);
};
