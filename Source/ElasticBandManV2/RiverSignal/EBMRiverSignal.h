#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMRiverSignal.generated.h"

namespace EBMRiver { struct FWork; }

UCLASS()
class ELASTICBANDMANV2_API UEBMRiverSignal final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    TSharedPtr<EBMRiver::FWork> State;
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float Dt) override;
    virtual TStatId GetStatId() const override;
    const EBMRiver::FWork* Site() const {return State.Get();}
};

