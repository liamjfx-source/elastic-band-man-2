#pragma once
#include "EBMHomeRide.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"

namespace EBMHomeRide
{
constexpr int32 Fare=40;
constexpr const TCHAR* Camp=TEXT("camp");
struct FStop
{
    TWeakObjectPtr<AActor> Marker;
    FString Key,Name;
    FTransform Frame=FTransform::Identity;
    bool IsCamp() const {return Key==Camp;}
    bool Allows(AEBMCharacter& H,const FVector& Centre,double Radius) const;
};
struct FArrival
{
    FVector Centre=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    TWeakObjectPtr<UPrimitiveComponent> Support;
};

AActor* Start(AEBMCharacter& H);
bool ClearToLeave(AEBMCharacter& H,FString& Reason);
bool Arrival(AEBMCharacter& H,const FStop& Stop,FArrival& Destination);
FString Travel(AEBMCharacter& H,const FStop& Stop,const FArrival& Destination);
}

