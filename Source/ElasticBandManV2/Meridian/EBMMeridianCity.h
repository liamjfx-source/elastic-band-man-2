#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMMeridianCar.h"
#include "EBMMeridianCity.generated.h"

class UBoxComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UTextRenderComponent;

struct FMeridianLift
{
    FVector Bottom=FVector::ZeroVector;
    FVector Top=FVector::ZeroVector;
    double Time=0,Duration=0;
    bool bUp=false;
    bool bRunning=false;
    UBoxComponent* Deck=nullptr; // Component is owned by the city actor.
};

struct FMeridianAirRoute
{
    TArray<FVector> Path;
    TArray<double> Distance;
    int32 First=0;
    int32 Count=0;
    double MetresPerSecond=0;
};

// One surveyed actor in the current map. All waypoints are local metres
// relative to that actor. It has no authority over the global game mode.
UCLASS()
class ELASTICBANDMANV2_API AEBMMeridianCity : public AActor
{
    GENERATED_BODY()
public:
    AEBMMeridianCity();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    UPROPERTY(EditInstanceOnly,Category="Meridian") bool bSiteReleased=false;
    UPROPERTY(EditInstanceOnly,Category="Meridian") FString ServicePlan;
    UPROPERTY(EditInstanceOnly,Category="Meridian") TObjectPtr<UStaticMesh> SwiftMesh;
    UPROPERTY(EditInstanceOnly,Category="Meridian") TObjectPtr<UStaticMesh> SkylarkMesh;
    UPROPERTY(EditInstanceOnly,Category="Meridian") TObjectPtr<UStaticMesh> RotorMesh;
    UPROPERTY(EditInstanceOnly,Category="Meridian") TObjectPtr<UStaticMesh> ShuttleMesh;
    UPROPERTY(EditInstanceOnly,Category="Meridian") TObjectPtr<UStaticMesh> LiftMesh;
    UPROPERTY(EditInstanceOnly,Category="Meridian",meta=(ClampMin="0",ClampMax="1"))
        float AirTrafficScale=1.f;

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Traffic;
    UPROPERTY(Transient) TArray<TObjectPtr<AEBMMeridianCar>> Cars;
    UPROPERTY(Transient) TArray<TObjectPtr<UBoxComponent>> LiftDecks;
    TArray<FMeridianStop> Stops;
    TSharedPtr<TArray<FMeridianRoadNode>> StreetNetwork;
    TArray<FTransform> Sites;
    TArray<FMeridianAirRoute> Routes;
    TArray<FMeridianLift> Lifts;
    double NextTraffic=0;
    FString LastPrompt;
    double PromptUntil=0;

    bool ReadServicePlan();
    void OpenGarage();
    void OpenLifts();
    void MoveLifts(double Dt);
    void MoveTraffic(double Now);
    void OnFoot(AEBMCharacter& Hero,APlayerController& PC);
};
