#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMCopperMX.generated.h"

class ACharacter;
class AEBMCharacter;
class USplineComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMCopper {struct FMeet;}

// One closed course in a private copy of Copper Works. The spline is the
// actual directed dirt centreline. It never resets landscape or track art.
UCLASS()
class AEBMCopperMX final : public AActor
{
    GENERATED_BODY()
    UPROPERTY(VisibleAnywhere, Category="Copper MX")
    TObjectPtr<USplineComponent> Circuit;
    UPROPERTY(EditInstanceOnly, Category="Copper MX",meta=(ClampMin="220.0",ClampMax="600.0"))
    float HalfTrackCm=385.f;
    UPROPERTY(EditInstanceOnly, Category="Copper MX")
    TArray<int32> RampPoints;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Bike;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Markers;
    UPROPERTY(Transient)
    TObjectPtr<UTextRenderComponent> Sign;
    TSharedPtr<EBMCopper::FMeet> Meet;

    UStaticMeshComponent* Part(const TCHAR* Name,bool StaticOnTrack=false);
    void Park();
    void Show();
public:
    AEBMCopperMX();
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Tick(float Dt) override;
    static AEBMCopperMX* Find(AEBMCharacter& Hero);
    EBMCopper::FMeet* Event() const {return Meet.Get();}
    bool Ride(AEBMCharacter& Hero);
    bool Return(AEBMCharacter& Hero);
    static void Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Out);
    static bool Drive(ACharacter* Hero,const FVector& Thrust,float& Speed,float& Friction,float& Brake);
    static bool Ramp(ACharacter* Hero,const FVector& Thrust,float Dt,double& SpeedZ);
};
