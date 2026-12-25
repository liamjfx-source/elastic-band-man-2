#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMMeridianFlow.generated.h"

class AEBMMeridianCity;
struct FMeridianStop;
struct FMeridianRoadNode;
class AEBMDayNightCycle;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

// Added only after the host has opened its own lift, garage and aircraft.
// Transient traffic has no collision, input, character, save or damage hooks.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMMeridianFlow : public UActorComponent
{
    GENERATED_BODY()
public:
    UEBMMeridianFlow();
    static void Open(AEBMMeridianCity& Host,UInstancedStaticMeshComponent* Sky,
                     const TArray<FMeridianStop>& Stops,const TArray<FMeridianRoadNode>& Network);
    virtual void TickComponent(float Dt,ELevelTick Kind,FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    struct FLane
    {
        int32 Road=0;
        TArray<FVector> Points;
        TArray<double> Run;
        FTransform Sample(double Arc) const;
        double Along(double From,double To) const;
    };
    struct FCar
    {
        FTransform Pose=FTransform::Identity;
        int32 Path=0,Leader=0;
        double Arc=0.,Speed=0.,Cruise=0.,Spin=0.,Room=0.,ProbeIn=0.;
        bool bGround=false,bBrake=false;
    };
    struct FPriority
    {
        int32 Road=INDEX_NONE;
        double Distance=DBL_MAX;
        bool bOccupied=false;
    };
    TArray<FLane> Lanes;
    TArray<FCar> Cars;
    TArray<FPriority> Priority;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Aircraft;
    TWeakObjectPtr<AEBMDayNightCycle> Clock;
    UPROPERTY(Transient) TArray<TObjectPtr<UInstancedStaticMeshComponent>> Layers;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Colours;
    TArray<TArray<FTransform>> Parts;
    double SeekClock=0.,NextTint=0.;
    int32 Limit=0;
    bool bReduced=false;

    bool Build(AEBMMeridianCity& Host,UInstancedStaticMeshComponent* Sky);
    static bool MatchSurvey(const FTransform& Origin,const TArray<FMeridianStop>& Stops,
                            const TArray<FMeridianRoadNode>& Network);
    bool MakeLanes(double Density);
    void Step(double Seconds,const FVector& Eye);
    void Probe(FCar& Car);
    void Paint(const FVector& Eye);
    void Lights(const FTransform& Body,bool bAir,bool bBrake);
    void Shade(double Now);
    void Hide();
};
