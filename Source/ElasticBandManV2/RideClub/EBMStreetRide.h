#pragma once
#include "EBMRideClub.h"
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

namespace EBMStreetRide
{
enum : int32 { Board, Scooter, BMX, Mountain, Count };
enum class EModel : uint8
{
    Deck,Truck,Roller,Step,Stem,Disk,Jump,ShortFork,Rim,Trail,LongFork,Tyre,Crank,Pedal
};
inline constexpr const TCHAR* Models[]={
    TEXT("Deck"),TEXT("Truck"),TEXT("Roller"),TEXT("Step"),TEXT("Stem"),TEXT("Disk"),TEXT("Jump"),
    TEXT("ShortFork"),TEXT("Rim"),TEXT("Trail"),TEXT("LongFork"),TEXT("Tyre"),TEXT("Crank"),TEXT("Pedal")
};
static_assert(UE_ARRAY_COUNT(Models)==int32(EModel::Pedal)+1);
constexpr int32 Pool=7; // four board wheels and two trucks, or a frame, fork, wheels, crank and pedals
constexpr double Throw=15.5;
constexpr int32 Finals=12;
inline constexpr const TCHAR* Page=TEXT("rideclub");

struct FSpec
{
    const TCHAR* ID;
    const TCHAR* Name;
    const TCHAR* Coach;
    int32 Price,Wood,Metal,Rubber;
    double Axle,Radius,GripX,GripY,GripZ,SeatX,Saddle,CrankZ,Gear,Boost,Top;
};
inline constexpr FSpec Kits[]={
    {TEXT("deck"),TEXT("Skateboard"),TEXT("Sideways stance with a kicking foot. Lean through bends."),
        13,2,1,1, 28,3.4,0,0,0,0,0,0, 190,1.36,920},
    {TEXT("step"),TEXT("Push scooter"),TEXT("Push off with your back foot. Keep both hands on the bar."),
        21,1,2,1, 40,10,29,21,107,0,0,0, 215,1.53,1010},
    {TEXT("jump"),TEXT("BMX bike"),TEXT("Short frame and quick steering. Carve small figure eights."),
        37,1,3,2, 49,26.5,35,25,96,-19,73,31, 385,1.69,1120},
    {TEXT("trail"),TEXT("Mountain bike"),TEXT("Big tyres and taller gears for open paths and gentle hills."),
        54,2,4,3, 56,33.5,37,29,105,-20,85,36, 512,1.84,1240}
};
static_assert(UE_ARRAY_COUNT(Kits)==Count);
inline bool Index(int32 I){return I>=0 && I<Count;}
inline FString Receipt(int32 I){return FString(Kits[I].ID)+TEXT(".kit");}
inline FString Gates(int32 I){return FString(Kits[I].ID)+TEXT(".pairs");}
inline bool Owns(const AEBMCharacter& H,const UEBMJourney& G,int32 I)
{
    return Index(I) && G.Get(Page,Receipt(I))>0 && H.Inventory.FindRef(Kits[I].Name)==1;
}
bool Award(AEBMCharacter& H,int32 I);

struct FRider
{
    int32 Type=INDEX_NONE;
    FGuid Session;
    TWeakObjectPtr<USkeletalMesh> Asset;
    TWeakObjectPtr<USkeletalMeshComponent> Mesh;
    FQuat Sole[2]{FQuat::Identity,FQuat::Identity};
    double Knuckle[2]{};
    FVector Feet[2]{FVector::ZeroVector,FVector::ZeroVector};
    FVector Hands[2]{FVector::ZeroVector,FVector::ZeroVector};
    FVector Pedals[2]{FVector::ZeroVector,FVector::ZeroVector};
    FTransform Frame=FTransform::Identity;
    FQuat Fork=FQuat::Identity;
    double Wheel=0.,Cycle=0.,Turn=0.,Drive=0.,At=-1.,Linked=-1.;
    FVector Centre=FVector::ZeroVector;
    uint64 Sample=MAX_uint64,Driven=MAX_uint64;
    FVector Last=FVector::ZeroVector,Bearing=FVector::ZeroVector;
    double Arc=0.,Distance=0.,FirstAt=-1.;
    int32 First=0;
    bool Bind(AEBMCharacter& H,UEBMJourney& Game,int32 I);
    bool Free(AEBMCharacter& H,const UEBMJourney* Game) const;
    bool Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Pose);
    bool Contact() const;
    void Judge(AEBMCharacter& H,float Dt);
    void BreakLine();
    void Interrupt();
};
}
