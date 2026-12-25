#pragma once

#include "CoreMinimal.h"
#include "EBMCalderwick.h"
#include "../EBMWorld.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"

// All gameplay geometry is measured in local metres. Convert to Unreal cm
// only at the world boundary. Never infer a level or a Z from the map name.
namespace Calderwick
{
    using FRow = TSharedPtr<FJsonObject>;

    struct FAction
    {
        FVector At, To;
        FString Kind, Key, Caption, Detail;
        double Reach = 2.35;
    };
    struct FInterior
    {
        FVector At, Half;
        double Yaw=0.;
        bool bDeep=false;
    };
    struct FBoard
    {
        FVector At;
        double Yaw=0.;
    };
    struct FPool
    {
        FVector At;
        double Yaw;
        FVector2D HalfSize;
        FString Key;
        int32 Damage;
        bool bHot;
    };
    struct FStrike
    {
        FVector Centre;
        double Yaw, HalfX, HalfY;
        bool bAnnular = false;
    };
    struct FWatch
    {
        FVector Home = FVector::ZeroVector;
        double Yaw=0., Leash=0., Due=0., Fire=0., CastAt=0., FlashUntil=0.;
        int32 Phase=0, Burst=0;
        FString Move;
        bool bStreet=false;
        double Spin=0., LastPose=-1.;
        TWeakObjectPtr<AEBMNode> Node;
        TWeakObjectPtr<UStaticMeshComponent> Lens, Crown;
        TArray<FStrike> Warnings;
    };
    struct FMissile
    {
        FVector End;
        double Flight, Delay;
        double WarnedAt = -1.;
        bool bFired = false;
    };
    struct FStreet
    {
        TArray<FVector> Path;
        TArray<double> Distance;
        TArray<double> Stops;
        double Length=0., Half=0.;
        bool Read(const TArray<TSharedPtr<FJsonValue>>& Points,bool bLoop);
        FVector Sample(double S,bool bLoop=true) const;
    };
    struct FMotor
    {
        FString Name;
        int32 Street=0, Direction=1;
        double S=0., Speed=0., Cruise=0., HoldUntil=-1., HalfLength=0.;
        double LastStop=-100.;
        FVector Pos=FVector::ZeroVector;
        FVector Forward=FVector::ForwardVector;
    };
    struct FPedestrian
    {
        FStreet Walk;
        double S=0., TurnTime=0., Pace=0., Phase=0.;
        int32 Direction=1, Style=0;
    };
    struct FClerk
    {
        FPedestrian Body;
        FString After;
        double Yaw=0., Spoken=-20.;
        FVector Foot=FVector::ZeroVector;
    };
    struct FBatch
    {
        UInstancedStaticMeshComponent* Mesh = nullptr;
        TArray<FTransform> Next;
        void Submit();
    };
}

class FCalderwickVisit
{
public:
    explicit FCalderwickVisit(AEBMCalderwick& In) : Host(In) {}
    bool Begin();
    void Close();
    void Step(double Now);
    bool Use(APlayerController* Controller);
    const Calderwick::FInterior* RoomAt(FVector Position) const;
private:
    AEBMCalderwick& Host;
    TMap<FString,UStaticMesh*> Models;
    TMap<FString,Calderwick::FBatch> Batches;
    TArray<Calderwick::FAction> Actions;
    TArray<Calderwick::FPool> Pools;
    TArray<Calderwick::FWatch> Guards;
    TArray<Calderwick::FMissile> Volley;
    TArray<Calderwick::FStreet> Streets;
    TArray<Calderwick::FMotor> Motors;
    TArray<Calderwick::FPedestrian> Citizens;
    TMap<FString,Calderwick::FClerk> Staff;
    TWeakObjectPtr<AActor> Clock;
    FVector ClockFace=FVector::ZeroVector;
    double ClockYaw=0., LastRoadTime=-1.;
    TArray<FVector> Vents;
    TArray<FVector> LavaBeds; // calibrated glowing surface, radius stored separately
    TArray<double> LavaRadii;
    TSet<FString> Isolated, Evidence;
    TArray<Calderwick::FBoard> Boards;
    TMap<FIntPoint,TArray<Calderwick::FInterior>> Rooms;
    TMap<FString,FString> Files;
    bool bReleased=false;
    TWeakObjectPtr<AEBMCharacter> Current;
    FVector Crater = FVector::ZeroVector;
    int32 Prompt=INDEX_NONE, Eruption=INDEX_NONE;
    double LastUse=-1., DamageAfter=-1., Epoch=0., NextNotice=0.;

    FVector Local(FVector P) const {return Host.GetActorTransform().InverseTransformPosition(P)*.01;}
    FVector World(FVector P) const {return Host.GetActorTransform().TransformPosition(P*100.);}
    double Bearing() const {return Host.GetActorRotation().Yaw;}
    FVector Feet(const AEBMCharacter& Hero) const;
    bool Read(const Calderwick::FRow& Root);
    bool ReadCivic(const Calderwick::FRow& Root);
    void HighStreet(FVector Pawn,double Now);
    void Pedestrian(const Calderwick::FPedestrian& Walker,double Progress,FVector Foot,double Yaw,double Gesture=0.);
    void MotorPose(Calderwick::FMotor& Car) const;
    void Mark(const TCHAR* Name, FVector Pos, FVector Size, double Yaw=0., double Pitch=0.);
    int32 Near(AEBMCharacter& Hero) const;
    bool MoveTo(AEBMCharacter& Hero, const Calderwick::FAction& Action);
    bool Visible(AEBMCharacter& Hero, FVector Point, AActor* Target=nullptr) const;
    bool Hurt(AEBMCharacter& Hero, int32 Amount, const FString& Reason, double Now);
    void Leave(AEBMCharacter* Hero, Calderwick::FWatch& Unit);
    bool Place(Calderwick::FWatch& Unit, const Calderwick::FRow& Row);
    void Telegraph(Calderwick::FWatch& Unit, FVector Pawn, FVector At, double Now);
    void PaintStrike(const Calderwick::FStrike& Strike, bool bFire, double Alpha);
    void Fight(Calderwick::FWatch& Unit, AEBMCharacter& Hero, FVector Pawn, double Now);
    void Erupt(AEBMCharacter* Hero, FVector Pawn, double Now);
    void PoolStep(AEBMCharacter& Hero,FVector Pawn,double Now);
};
