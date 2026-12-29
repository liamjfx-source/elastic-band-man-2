#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMHopStick.generated.h"

class AEBMCharacter;
class ACharacter;
class UStaticMeshComponent;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMHop {struct FRide;}

UCLASS(Transient)
class UEBMHopStick final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Kit;
    TSharedPtr<EBMHop::FRide> Ride;
    void Hide();
    bool Ready() const;
public:
    UEBMHopStick();
    static void Install(AEBMCharacter& Hero);
    static bool Available(AEBMCharacter& Hero);
    static bool Chosen(AEBMCharacter& Hero);
    static bool Select(AEBMCharacter& Hero,bool bOn);
    static void Capture(USkeletalMeshComponent* Mesh,bool bAvailable,bool bGrounded,EBMCoilReach::FFrame& Out);
    static bool Spring(ACharacter* Hero,const FVector& Acceleration,float Dt,double& SpeedZ);
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Function) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

