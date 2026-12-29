#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMInlineSkates.generated.h"

class AEBMCharacter;
class ACharacter;
class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMSkate {struct FRun;}

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMInlineSkates final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Models;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    TSharedPtr<EBMSkate::FRun> Run;
    void Fold();
    bool Ready() const;
public:
    UEBMInlineSkates();
    static void Install(AEBMCharacter& Hero);
    static bool Available(AEBMCharacter& Hero);
    // Scoped by the real walking integrator for ONE CalcVelocity call.
    static bool Glide(ACharacter* H,const FVector& Acceleration,float& Speed,float& Friction,float& Brake);
    static void Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Out);
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Step) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
