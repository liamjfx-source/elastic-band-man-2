#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMSkyWays.generated.h"

class AEBMSkyTaxi;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FSkyCabLane;
struct FSkyCabPort;

// Added only by the admitted local taxi. No scene search for a route,
// independent clock, movement, customer, reservation or trip controller.
UCLASS(Transient)
class UEBMSkyWays final : public UActorComponent
{
    GENERATED_BODY()
public:
    UEBMSkyWays();
    static void Join(AEBMSkyTaxi& Taxi,const TArray<FSkyCabLane>& Lanes,
                     const TArray<FSkyCabPort>& Ports,float Density);
    void Display(int32 From,int32 To,const FVector& Cabin,bool bChoosing,bool bBack,bool bWaiting);
private:
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Light;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Signals;
    TArray<FTransform> Bays;
    double NextSky=-1.;
    double NextSignal=-1.;
    bool bStill=false;
    int32 PriorSource=INDEX_NONE;
    int32 PriorGoal=INDEX_NONE;
    int32 PriorMode=INDEX_NONE;
};

