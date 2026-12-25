#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMRideClub.generated.h"

class AEBMCharacter;
class ACharacter;
class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMeshComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMStreetRide {struct FRider;}

UCLASS(Transient)
class UEBMRideClub final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> Library;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    TSharedPtr<EBMStreetRide::FRider> Rider;
    bool Ready() const;
    void Hide();
    void Draw();
public:
    UEBMRideClub();
    static void Install(AEBMCharacter& Hero);
    static bool Available(AEBMCharacter& Hero);
    static int32 Chosen(AEBMCharacter& Hero);
    static bool Other(AEBMCharacter& Hero);
    static bool Select(AEBMCharacter& Hero,int32 Which);
    static void Capture(USkeletalMeshComponent* Mesh,bool bFree,EBMCoilReach::FFrame& Out);
    static bool Coast(ACharacter* Hero,const FVector& Push,float& Speed,float& Friction,float& Brake);
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Function) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
