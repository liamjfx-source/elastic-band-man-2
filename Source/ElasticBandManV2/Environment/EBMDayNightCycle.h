#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMDayNightRules.h"
#include "EBMDayNightCycle.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class ULocalLightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkyLightComponent;
class UStaticMeshComponent;

// Placed explicitly in a copy of the current world. Only changes the game world.
UCLASS(Blueprintable)
class ELASTICBANDMANV2_API AEBMDayNightCycle : public AActor
{
    GENERATED_BODY()

public:
    AEBMDayNightCycle();

    UPROPERTY(EditAnywhere, Category="EBM|Clock")
    bool bStartAtBeginPlay = true;

    UPROPERTY(EditAnywhere, Category="EBM|Clock", meta=(ClampMin="0", ClampMax="24"))
    double StartHour = 12.0;

    // Updates once per second and uses emissive materials without extra local lights.
    // The mobile targets use this path automatically.
    UPROPERTY(EditAnywhere, Category="EBM|Lighting")
    bool bLowCost = false;

    UPROPERTY(EditAnywhere, Category="EBM|Lighting", meta=(ClampMin="0", ClampMax="32"))
    int32 LocalLightBudget = 8;

    UPROPERTY(EditAnywhere, Category="EBM|Lighting", meta=(ClampMin="100", ClampMax="20000"))
    double LocalLightDistanceCm = 5000.0;

    UFUNCTION(BlueprintCallable, Category="EBM|Clock")
    bool StartCycle();

    UFUNCTION(BlueprintCallable, Category="EBM|Clock")
    void StopCycle();

    UFUNCTION(BlueprintPure, Category="EBM|Clock")
    double GetHour() const;

    UFUNCTION(BlueprintCallable, Category="EBM|Clock")
    void SetHour(double Hours);

    UFUNCTION(BlueprintCallable, Category="EBM|Clock")
    void FreezeClock(bool bFreeze);

    // Call after streaming in another district. No actor searches happen in Tick.
    UFUNCTION(BlueprintCallable, Category="EBM|Lighting")
    void RefreshRooms();

    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    struct FWindow
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        TWeakObjectPtr<UMaterialInstanceDynamic> Instance;
        TWeakObjectPtr<UMaterialInterface> OriginalOverride;
        EBMDayNight::Room Schedule;
        int32 Slot = 0;
        float Applied = 0.0f;
    };

    struct FFixture
    {
        TWeakObjectPtr<ULocalLightComponent> Component;
        EBMDayNight::Room Schedule;
        float NightIntensity = 0.0f;
        float Applied = 0.0f;
        float Target = 0.0f;
    };

    struct FDistance
    {
        int32 Index;
        double RankCm;
        double Weight;
    };

    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<USkyLightComponent> SkyFill;
    TWeakObjectPtr<UExponentialHeightFogComponent> Fog;

    FRotator NoonRotation = FRotator::ZeroRotator;
    FLinearColor NoonSun, NoonSky, NoonFog;
    float SunLux = 0.0f;
    float SkyIntensity = 0.0f;
    float FogDensity = 0.0f;

    bool bActive = false;
    bool bFrozen = false;
    bool bEconomy = false;
    double AnchorSeconds = 0.0;
    double AnchorHour = 12.0;
    TArray<FWindow> Windows;
    TArray<FFixture> Fixtures;
    TSet<TWeakObjectPtr<ULocalLightComponent>> ReleasedLights;
    TArray<FDistance> Nearby;

    bool BindDaylight();
    void BindWindow(UStaticMeshComponent* Mesh, const EBMDayNight::Room& Schedule);
    void UpdateLighting();
    void UpdateFixtures(double Hours);
    void ReleaseRooms();
};
