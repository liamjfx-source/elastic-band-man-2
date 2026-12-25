#pragma once
#include "EBMMeadowGolf.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace EBMMeadow
{
constexpr double Radius=5.6; // a slightly oversized, easy-to-see practice ball
constexpr double Mouth=31.;
constexpr double Rate=1./120.;
constexpr double Grip=78.;
constexpr double Impact=.51;
constexpr int32 Limit=12;
constexpr int32 Dots=12;
inline constexpr const TCHAR* Page=TEXT("meadow");
inline FString Best(int32 I){return FString::Printf(TEXT("flag%d"),I+1);}

enum class EPlay : uint8 { Waiting, Rest, Meter, Swing, Flight, Rolling, Holed };

struct FLane
{
    FVector Tee=FVector::ZeroVector,Hole=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Flag,TeeRef,CupRef;
    bool bHasFlag=false;
    TArray<TWeakObjectPtr<AActor>> Sand;
    bool Ready() const;
    bool InSand(const FVector& Here) const;
};

struct FRound
{
    TWeakObjectPtr<AEBMMeadowGolf> Owner;
    TWeakObjectPtr<AEBMCharacter> Hero;
    FGuid Session;
    FLane Courses[3];
    EPlay Stage=EPlay::Waiting;
    int32 Index=INDEX_NONE,Shots=0,Aim=0;
    bool Easy=true,bScored=false;
    FVector Ball=FVector::ZeroVector,Velocity=FVector::ZeroVector,Lie=FVector::ZeroVector;
    FVector Forward=FVector::ZeroVector,Stand=FVector::ZeroVector;
    double Level=.5,Carry=0.,Elapsed=0.,Slow=0.,MeterAt=0.,SwingAt=-1.,StruckAt=-1.;
    uint64 LastPress=MAX_uint64,Presented=MAX_uint64;
    FTransform Club=FTransform::Identity;
    FVector Hands[2]{FVector::ZeroVector,FVector::ZeroVector};
    TArray<FVector> Path;
    int32 NextDot=0;
    double TrailAt=0.;
    bool Bind(AEBMMeadowGolf& A,const TArray<FEBMMeadowLane>& Holes);
    bool Match(AEBMCharacter& H) const;
    void Reset();
    void Begin(int32 Hole);
    int32 Nearest(const AEBMCharacter& H) const;
    bool Address(AEBMCharacter& H) const;
    bool Putting() const;
    double Metres() const;
    double Strength(double Now) const;
    void Press(AEBMCharacter& H);
    void Cancel();
    bool Pose(AEBMCharacter& H,USkeletalMeshComponent& Body,EBMCoilReach::FFrame& Frame);
    bool Contact(USkeletalMeshComponent& Body,FTransform& Result) const;
    void Strike(AEBMCharacter& H);
    bool Ground(int32 I,const FVector& Point,FHitResult& Hit,double Up=35.,double Down=80.) const;
    bool InPlay(const FVector& Point) const;
    void Drop(AEBMCharacter& H,const TCHAR* Message);
    bool Sink(const FVector& From,const FVector& To);
    void Simulate(AEBMCharacter& H,double Dt);
    void Score(AEBMCharacter& H);
};
}
