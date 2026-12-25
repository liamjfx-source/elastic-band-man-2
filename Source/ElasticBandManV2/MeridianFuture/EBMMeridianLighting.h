#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMMeridianLighting.generated.h"

class USpotLightComponent;
class AEBMDayNightCycle;

// A single local pool. Mounts are measured in centimetres relative to the
// surveyed city. There is no district clock or change to world exposure.
UCLASS()
class ELASTICBANDMANV2_API AEBMMeridianLighting : public AActor
{
    GENERATED_BODY()

public:
    AEBMMeridianLighting();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditInstanceOnly, Category="Meridian|Lighting")
    TArray<FVector> MountsCm;

    // RGB in linear space. A is a discrete circuit code (0 street, 1 door, 2 room).
    UPROPERTY(EditInstanceOnly, Category="Meridian|Lighting")
    TArray<FLinearColor> Channels;

    // Extra simultaneous direct beams for the whole city. Emission remains
    // visible at zero. No component created per window, room or lamp pole.
    UPROPERTY(EditInstanceOnly, Category="Meridian|Lighting", meta=(ClampMin="0", ClampMax="24"))
    int32 BeamBudget=12;

    UPROPERTY(EditInstanceOnly, Category="Meridian|Lighting")
    bool bReduced=false;

    UPROPERTY(EditInstanceOnly, Category="Meridian|Lighting")
    bool bEnableBeams=false;

private:
    struct FLampChoice
    {
        int32 Mount;
        double Rank;
        float Intensity;
    };

    struct FSlot
    {
        int32 Mount=INDEX_NONE;
        float Current=0.f;
        float Target=0.f;
    };

    UPROPERTY(Transient)
    TArray<TObjectPtr<USpotLightComponent>> Beams;

    TWeakObjectPtr<AEBMDayNightCycle> Clock;
    TMap<FIntVector,TArray<int32>> Cells;
    TArray<FSlot> Slots;
    TArray<FLampChoice> Nearby;
    double NextScan=0;
    double NextClockSearch=0;

    void Select(const FVector& Eye,double Hour);
    void AttachBeam(int32 Index,int32 Source);
};

