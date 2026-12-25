#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMSkyPilot.generated.h"

class AEBMCharacter;
class AEBMMeridianCar;
class UAnimSequence;
class USkeletalMeshComponent;
class UStaticMeshComponent;

// Optional visual attached to the successful Meridian car trip. The car
// remains the only vehicle, movement, controls, camera and driver owner.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMSkyPilot final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Rider;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Tub;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Glass;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Yoke;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Meter;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Brake;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Sweep;
    TWeakObjectPtr<UStaticMeshComponent> Covered;
    TWeakObjectPtr<AEBMCharacter> Driver;
    double Turn=0.;
    bool bOwned=false;

    bool Build(AEBMMeridianCar& Car,AEBMCharacter& Hero,UStaticMeshComponent& Original);
    void Clear();

public:
    static void Seat(AEBMMeridianCar& Car,AEBMCharacter& Hero,UStaticMeshComponent& Original);
    static void Instruments(AEBMMeridianCar& Car,double Dt,double Steer,double Charge,bool Braking);
    static void Leave(AEBMMeridianCar& Car);
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
