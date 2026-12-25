#pragma once
#include "EBMRelayBook.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace EBMRelay
{
inline bool Released(const AEBMMeridianCar& Car)
{
    const auto* Host=Cast<AEBMMeridianCity>(Car.GetOwner());
    return Enabled() && IsValid(Host) && Car.HasAuthority() && Host->IsActorTickEnabled() &&
        Host->bSiteReleased && Host->GetWorld()==Car.GetWorld() && Car.GetNetMode()==NM_Standalone &&
        !Car.IsHidden() && !Car.GetActorLocation().ContainsNaN() && Car.GetActorEnableCollision();
}

struct FLog
{
    TWeakObjectPtr<AEBMCharacter> Driver;
    FGuid Session;
    int32 Next=INDEX_NONE;
    FVector Last=FVector::ZeroVector;
    FVector From=FVector::ZeroVector;
    double Distance=0.,Air=0.,Started=0.;

    UEBMJourney* Same(AEBMMeridianCar& Car) const
    {
        auto* H=Driver.Get();
        auto* PC=H?Cast<APlayerController>(H->GetController()):nullptr;
        auto* Run=H?UEBMJourney::Find(*H):nullptr;
        if(!H || !Run || !Run->Writable() || Run->Ticket().Session!=Session || !PC ||
           !Released(Car) || !PC->IsLocalController() || !Car.IsActorTickEnabled() ||
           H->GetAttachParentActor()!=&Car || H->Bands<=0 || !H->IsHidden() ||
           H->GetActorEnableCollision() || PC->GetPawn()!=H || !AEBMMeridianCar::Drives(*PC)) return nullptr;
        return Run;
    }

    // Called after the actual native Steps, once per driver frame. These
    // samples can reject a round, never move a car or accept a stop.
    void Follow(AEBMMeridianCar& Car,double Delta,bool Flying)
    {
        if(Next==INDEX_NONE) return;
        const FVector Point=Car.GetActorLocation();
        const double Step=FVector::Dist2D(Point,Last);
        if(!Same(Car) || !FMath::IsFinite(Delta) || Delta<=0. || Delta>.126 ||
           Point.ContainsNaN() || Step>(Car.CanFly()?6500.:3500.)*Delta+6. ||
           FMath::Abs(Point.Z-Last.Z)>1900.*Delta+52. || (Flying && !Car.CanFly()))
        {
            Next=INDEX_NONE;
            return;
        }
        Distance+=Step;
        if(Flying) Air+=Step;
        Last=Point;
    }

    FString Stop(AEBMMeridianCar& Car,int32 Step,int32 Hub,bool Final,const FVector& Bay,double Now,bool Floor)
    {
        const bool Flight=Car.CanFly();
        const int32 LastStep=Flight?4:5;
        auto* Run=Same(Car);
        auto* H=Driver.Get();
        const FVector Pos=Car.GetActorLocation();
        const auto Reject=[&]() -> FString
        {
            Next=INDEX_NONE;
            return TEXT("Practice round only. Start at Relay Works for a paid run.");
        };
        if(!H || !Run || !Floor || !FMath::IsFinite(Now) || Bay.ContainsNaN() ||
           FVector::Dist2D(Pos,Bay)>=850. || FMath::Abs(Pos.Z-83.-Bay.Z)>=75.) return Reject();
        if(Step==INDEX_NONE)
        {
            if(Hub!=0 || Final) return Reject();
            Next=0;
            Last=From=Pos;
            Started=Now;
            Distance=Air=0.;
            return {};
        }
        const int32 Expected=Step==LastStep?0:Step+(Flight?2:1);
        const double Chord=FVector::Dist2D(Pos,From);
        if(Next==INDEX_NONE || Step!=Next || Step<0 || Step>LastStep || Hub!=Expected ||
           Final!=(Step==LastStep) || Now<=Started || !Last.Equals(Pos,1.) ||
           Chord<1200. || Distance+5.<Chord ||
           (Flight && Air<FMath::Min(3500.,Chord*.2))) return Reject();
        From=Pos;
        Distance=Air=0.;
        ++Next;
        if(!Final) return {};
        Next=INDEX_NONE;
        return Award(*H,*Run,Flight,Now-Started);
    }
};
}
