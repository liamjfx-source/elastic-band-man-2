#pragma once
#include "EBMCopperMX.h"
#include "../EBMWorld.h"
#include "../EBMCoilAnim.h"
#include "../RideClub/EBMRideClub.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "../Storybook/EBMStorybook.h"
#include "CoreGlobals.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace EBMCopper
{
constexpr int32 Gates=12;
constexpr double WheelBase=124.;
constexpr double Tyre=33.;
constexpr double Pace=1575.;
inline constexpr const TCHAR* Page=TEXT("coppermx");

struct FPoint
{
    FVector P=FVector::ZeroVector;
    FVector F=FVector::ForwardVector;
    double S=0.,Side=0.;
};
struct FStrip
{
    TArray<FVector> Ground;
    TArray<double> Ramps;
    FPoint Gate[Gates];
    double Length=0.,Width=0.,Pitch=0.;
    bool Survey(USplineComponent& Spline,double HalfWidth,const TArray<int32>& Lips);
    bool Project(const FVector& Pos,FPoint& Out) const;
    double Difference(double A,double B) const;
    bool AtStart(const AEBMCharacter& H) const;
    bool AtRamp(double S) const;
};
struct FMeet
{
    FStrip Track;
    TWeakObjectPtr<AEBMCharacter> Hero;
    TWeakObjectPtr<USkeletalMeshComponent> Mesh;
    TWeakObjectPtr<USkeletalMesh> Skin;
    FGuid Session;
    FQuat Soles[2]{FQuat::Identity,FQuat::Identity};
    double Knuckle[2]{};
    FVector Grip[2]{FVector::ZeroVector,FVector::ZeroVector};
    FVector Feet[2]{FVector::ZeroVector,FVector::ZeroVector};
    FTransform Chassis=FTransform::Identity;
    FQuat Steering=FQuat::Identity;
    FVector Wheel[2]{FVector::ZeroVector,FVector::ZeroVector};
    FVector Last=FVector::ZeroVector,Previous=FVector::ZeroVector,FlightFrom=FVector::ZeroVector;
    double Angle=0.,Turn=0.,Landing=0.,Linked=-1.,PoseAt=-1.,Start=-1.,Progress=0.,S=0.,Odometer=0.;
    double Airborne=-1.,Cooldown=-1.,Peak=0.,LastStep=-1.;
    int32 Next=0,Hops=0;
    uint64 Sample=MAX_uint64,Motor=MAX_uint64;
    bool Descended=false;
    bool Selected() const {return Session.IsValid();}
    bool Same(AEBMCharacter& H) const;
    bool Select(AEBMCharacter& H);
    void End();
    bool Free(AEBMCharacter& H) const;
    bool Rolling(AEBMCharacter& H) const;
    bool Launch(AEBMCharacter& H,const FVector& Push,double& SpeedZ);
    bool Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Out);
    bool Contact() const;
    bool Cross(AEBMCharacter& H,double Dt);
    void Finish(AEBMCharacter& H,double Seconds);
};

bool Surface(UWorld& World,const FVector& P,double Above,double Below,const AActor* Ignore,FHitResult& Hit);
}
