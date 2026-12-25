#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMFootfall.generated.h"

class AEBMMeridianCity;
class AEBMDayNightCycle;
class UInstancedStaticMeshComponent;

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMFootfall final : public UActorComponent
{
    GENERATED_BODY()
public:
    UEBMFootfall();
    static void Open(AEBMMeridianCity& City);
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    struct FWalker
    {
        FVector A=FVector::ZeroVector;
        FVector Axis=FVector::ForwardVector;
        double Length=0.,Along=0.,Heading=0.,Sign=1.,Phase=0.,Scale=1.,Cruise=120.,Speed=0.;
        double Pause=0.,Yield=0.,Look=0.,Wave=0.,Sense=0.,Shelf=0.;
        bool bGreeted=false,bStalled=false,bOverlap=false;
        int32 Face=0,Coat=0,ShopSide=1;
        FVector Feet() const {return A+Axis*Along;}
    };

    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pieces;
    TArray<TArray<FTransform>> Batch;
    TWeakObjectPtr<AEBMDayNightCycle> Sky;
    TMap<int32,FWalker> Walkers;
    TMap<int32,double> Unavailable;
    TMap<FIntPoint,TArray<int32>> Cells;
    bool bReduced=false;
    double SearchAt=0.,ClockAt=0.,Density=1.;
    int32 Limit=0;

    bool Create(AEBMMeridianCity& City);
    void ResetScene();
    void Populate(const FVector& Eye,double Now);
    bool ValidFloor(FVector Local) const;
    bool Clear(FWalker& W,bool bWholeRoute) const;
    void Move(FWalker& W,double Dt,const FVector& Visitor);
    void Pose(const FWalker& W,double Now);
    void Submit();
};
