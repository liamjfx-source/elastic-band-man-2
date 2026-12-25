#pragma once
#include "EBMHopStick.h"
#include "../Workshop/EBMWorkshop.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../EBMCoilAnim.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

namespace EBMHop
{
inline constexpr const TCHAR* Item=TEXT("Pogo stick");
inline constexpr const TCHAR* Page=TEXT("hopper");
inline constexpr const TCHAR* Models[]={TEXT("Toe"),TEXT("Helix"),TEXT("Frame"),TEXT("Stream"),TEXT("Stream"),TEXT("Stream")};
constexpr int32 Finish=60;
constexpr double Rest=14.; // spring seat at full extension, cm
constexpr double Stroke=8.;
constexpr double ArmTime=.185;
constexpr double GripZ=99.;
constexpr double BarHalf=16.6;
constexpr double Tread=8.;
inline int32 Ribbons(int32 N){return int32(N>=3)+int32(N>=15)+int32(N>=Finish);}
inline bool Owns(const AEBMCharacter& H,const UEBMJourney& Run)
{
    return Run.Get(Page,TEXT("from"))!=0 && H.Inventory.FindRef(Item)==1;
}
bool Land(AEBMCharacter& H);

struct FRide
{
    FGuid Session;
    TWeakObjectPtr<USkeletalMesh> Asset;
    TWeakObjectPtr<USkeletalMeshComponent> Mesh;
    FQuat Sole[2]{FQuat::Identity,FQuat::Identity};
    double Knuckle[2]={};
    FTransform Tool=FTransform::Identity;
    FVector Start=FVector::ZeroVector,Last=FVector::ZeroVector;
    FVector Feet[2],Palms[2];
    double LastLinked=-1.,Pushed=-1.,Launched=-1.,Next=0.,Height=0.,Seat=Rest,Squash=0.;
    uint64 Sample=MAX_uint64;
    bool bAir=false,bRisen=false,bDown=false;
    bool Bind(AEBMCharacter& H,UEBMJourney& Game);
    bool Free(AEBMCharacter& H,const UEBMJourney* Game) const;
    bool Permit(AEBMCharacter& H,const FVector& Accel,double& SpeedZ);
    bool Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Pose);
    bool Contact() const;
    void Interrupt();
};
}

