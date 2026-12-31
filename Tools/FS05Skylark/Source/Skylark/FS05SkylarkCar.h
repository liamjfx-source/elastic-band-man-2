#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FS05SkylarkCar.generated.h"

class UAnimSequence;
class UBoxComponent;
class UCameraComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;

// Visual and collision owner only. Motion and input are advanced by the
// existing Four Shores controller through FFS05SkyFleet::Update.
UCLASS(Transient, NotPlaceable, NotBlueprintable)
class AFS05SkylarkCar final : public AActor
{
    GENERATED_BODY()
public:
    AFS05SkylarkCar();
    bool Prepare(USkeletalMeshComponent& Source, UStaticMesh& Rotor);
    bool Seat(USkeletalMeshComponent& Source);
    void Unseat();
    bool DriverReady(const USkeletalMeshComponent& Source) const;
    void Animate(double YokePosition, double Charge, bool bBraking, double Spin,
                 double Tilt, double Climb, bool bFlying);
    void Look(double Yaw, double Pitch, double Distance);

private:
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> Hull;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Duct;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Canopy;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Yoke;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Gauge;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Brake;
    UPROPERTY(Transient) TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Chase;
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Rider;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Sweep;
};
