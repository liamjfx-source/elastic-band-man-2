#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMRelayGarage.generated.h"

class AEBMCharacter;
class AEBMMeridianCar;
class UEBMJourney;
class UStaticMesh;
class UStaticMeshComponent;
namespace EBMRelay {struct FLog;}

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMRelayGarage final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> Stock;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Parked;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Cabin;
    TWeakObjectPtr<UStaticMeshComponent> Finish;
    TSharedPtr<EBMRelay::FLog> Log;
    int32 Style=0;
    bool Paint(int32 Id);
    void Refresh();

public:
    UEBMRelayGarage();
    static void Join(AEBMMeridianCar& Car,UStaticMeshComponent& Body);
    static void Seat(AEBMMeridianCar& Car,AEBMCharacter& Hero,int32& Rounds,double& Best);
    static void End(AEBMMeridianCar& Car);
    static void Sample(AEBMMeridianCar& Car,double Dt,bool Flying);
    static double Rate(AEBMMeridianCar& Car);
    static FString Transfer(AEBMMeridianCar& Car,int32 Step,int32 Hub,bool Last,
                            const FVector& Bay,double Now,bool Supported);
    static UStaticMesh* Interior(AEBMMeridianCar& Car,UStaticMesh* Fallback);
    static UEBMRelayGarage* Find(AEBMCharacter& Hero,bool Flight);
    bool Available(const AEBMCharacter& Hero) const;
    bool Beside(AEBMCharacter& Hero) const;
    bool CanPaint(int32 Id) const;
    bool Fit(AEBMCharacter& Hero);
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
