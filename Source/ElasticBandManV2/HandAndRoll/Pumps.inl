// Include once in EBMReachHand.cpp before namespace EBMReach.
// Keep #127's normal layout available when the optional river is absent.
#if __has_include("../RiverSignal/EBMRiverWork.h")
#include "../RiverSignal/EBMRiverWork.h"
#endif

namespace EBMReach::Pump
{
constexpr int32 Lab=-2;
constexpr int32 Works=-3;
bool Is(int32 Id){return Id==Lab || Id==Works;}

bool Point(AEBMCharacter& H,int32 Id,AActor*& Actor,FVector& P,bool& Done)
{
#if defined(EBM_RIVER_PRESS_V1)
    if(!Is(Id) || !H.GetWorld()) return false;
    const auto* River=H.GetWorld()->GetSubsystem<UEBMRiverSignal>();
    const auto* Work=River?River->Site():nullptr;
    const auto* Run=UEBMJourney::Find(H);
    if(!Run || !Work || !Work->Current(H,*Run) || !Run->Get(EBMRiver::Page,TEXT("open")) ||
       !EBMBook::Ready(H)) return false;
    const int32 I=Id==Lab?0:1;
    Actor=Work->Scene.Root.Get();
    // Aim slightly above the hub to leave the full volume of the wrist clear.
    P=Work->Place.At[I]+FVector(0,0,15);
    Done=Run->Get(EBMRiver::Page,EBMRiver::Keys[I])!=0;
    return IsValid(Actor) && !P.ContainsNaN();
#else
    return false;
#endif
}
}

bool EBMReach::FHand::Presses(AEBMCharacter& H,const AActor* Face,int32 Wheel) const
{
    if((Wheel!=0 && Wheel!=1) || Valve!=(Wheel==0?Pump::Lab:Pump::Works) ||
       Phase<.26 || Phase>=.389 || !Face || Fixture.Get()!=Face || ReturnAt>=0. ||
       !AEBMController::CanReach(H) || !Still(H)) return false;
    AActor* Current=nullptr;
    FVector Hub;
    bool Done=false;
    return Pump::Point(H,Valve,Current,Hub,Done) && !Done && Current==Face &&
           End.Equals(Hub,.5) && Wrist.Equals(Hub,.5);
}

