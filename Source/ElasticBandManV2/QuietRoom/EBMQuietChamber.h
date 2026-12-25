#pragma once
#include "EBMQuietRoom.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"

class UStaticMeshComponent;
class UBoxComponent;

namespace EBMQuiet
{
inline constexpr const TCHAR* Page=TEXT("firstflight");
inline constexpr int32 Answer[]={2,1,3}; // wheel, heart, bell

// A frame is placed in the side recess of Research. +X runs away from
// the marked aisle into the booth. Origin is on the B1 floor at the door.
struct FSurvey
{
    TWeakObjectPtr<AActor> Lab,Arrival;
    TWeakObjectPtr<UPrimitiveComponent> Floor;
    FTransform Mark,Ground,Frame;
    bool Search(AEBMCharacter& H);
    bool Current() const;
    bool Reached(AEBMCharacter& H,bool bInside,AActor& Installed) const;
};

struct FRoom
{
    FSurvey Site;
    FGuid Session;
    TWeakObjectPtr<AEBMCharacter> Owner;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UStaticMeshComponent> Screen,Reels[2],Dials[3],Bird;
    TWeakObjectPtr<UBoxComponent> Lock;
    int32 Count[3]={1,1,1};
    int32 Tries=0;
    double Lift=0.,Retry=0.,Prompt=0.;
    bool bMissing=false,bCarried=false;
    double Flight=-10.;
    bool Build(AEBMCharacter& H,bool bOpened);
    void Paint(double Now,bool bTaken);
    void Clear();
    bool Present(AEBMCharacter& H) const;
    bool Front(AEBMCharacter& H) const;
    bool Inside(AEBMCharacter& H) const;
    void Step(AEBMCharacter& H,UEBMJourney& Run,double Now,double Dt);
};
}

