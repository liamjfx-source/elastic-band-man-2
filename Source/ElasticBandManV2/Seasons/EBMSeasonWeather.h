#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMSeasonWeather.generated.h"

class AEBMDayNightCycle;
class UInstancedStaticMeshComponent;
namespace EBMSeasons { struct FField; }

// Spawned transiently by the one admitted daylight actor in standalone play.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMSeasonWeather final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Layers;
    TSharedPtr<EBMSeasons::FField> Field;
    void Hide();
    void Release();

public:
    UEBMSeasonWeather();
    static void Begin(AEBMDayNightCycle& Sun);
    static void Stop(AEBMDayNightCycle& Sun);
    static bool Enabled();
    bool Running() const;
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

