#pragma once
#include "CoreMinimal.h"

class AActor;
class AEBMCharacter;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
struct FMeridianRoadNode;
struct FSkyCabPort;

namespace EBMCoach
{
enum class EStep : uint8 { Progress, Arrived, Waiting };

struct FNode
{
    FVector Point;
    double Distance=0.,Limit=0.;
};

struct FRoute
{
    FTransform City=FTransform::Identity;
    TSharedPtr<const TArray<FMeridianRoadNode>> Streets;
    FTransform Departure=FTransform::Identity,Arrival=FTransform::Identity;
    TArray<FTransform> Sites,Stands;
    TArray<int32> Mouths;
    TArray<FNode> Path;
    bool Read(const FTransform& Owner,const TArray<FTransform>& Courts,
              TSharedPtr<const TArray<FMeridianRoadNode>> Graph,const TArray<FSkyCabPort>& Stops);
    bool Plan(int32 From,int32 To);
    FTransform At(double Distance,double& Limit) const;
    double Length() const {return Path.IsEmpty()?0.:Path.Last().Distance;}
private:
    bool Road(int32 From,int32 To,TArray<FVector>& Centre) const;
    void Push(const FVector& P,double Limit);
    void Curve(const FVector& A,const FVector& B,const FVector& C,const FVector& D,double Limit);
    void Apron(int32 Index,bool Out);
};

struct FLine
{
    static TSharedPtr<FLine> Bind(AActor& Carrier,UStaticMeshComponent& Hull,UStaticMeshComponent& Door,
               UStaticMesh* SwiftMesh,const TArray<FTransform>& Courts,
               TSharedPtr<const TArray<FMeridianRoadNode>> Graph,const TArray<FSkyCabPort>& Stops);
    bool Plan(AEBMCharacter& Hero,int32 From,int32 To);
    bool Dock(AEBMCharacter& Hero,const FTransform& Stand) const;
    void Show(bool Enabled);
    EStep Drive(AEBMCharacter& Hero,double Dt,bool Skip);
    double Remaining() const {return FMath::Max(0.,Route.Length()-FMath::Max(Arc,Checked))*.01;}

private:
    FRoute Route;
    TWeakObjectPtr<AActor> Vehicle;
    TWeakObjectPtr<UStaticMeshComponent> Root;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Trim,Tyres;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Flow;
    TWeakObjectPtr<UBoxComponent> Cell;
    double Arc=0.,Speed=0.,Checked=0.,Rotation=0.;
    bool Clear(AEBMCharacter& Hero,const FTransform& A,const FTransform& B,bool OnlyStatic) const;
    bool Surface(AEBMCharacter& Hero,const FTransform& Pose) const;
    bool Gap(const FTransform& Pose) const;
    void WheelPose(double Steer);
};
}

