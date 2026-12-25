#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMReclaimTable.generated.h"

class AEBMCharacter;
namespace EBMReclaim {struct FDisplay;}

UCLASS()
class ELASTICBANDMANV2_API UEBMReclaimTable final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    TSharedPtr<EBMReclaim::FDisplay> Work;
public:
    bool ShouldCreateSubsystem(UObject* Outer) const override;
    void Initialize(FSubsystemCollectionBase& Collection) override;
    void Deinitialize() override;
    void Tick(float Dt) override;
    TStatId GetStatId() const override;
    void Start(AEBMCharacter& H,int32 Lane,int32 Batches,bool Home);
};

