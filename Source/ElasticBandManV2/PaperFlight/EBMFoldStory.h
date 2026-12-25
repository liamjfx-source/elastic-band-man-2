#pragma once
#include "../Storybook/EBMStorybook.h"
#include "../EBMWorld.h"
#include "EBMPaperFlight.h"

namespace EBMFold
{
inline constexpr const TCHAR* Page=TEXT("swallows");
struct FBird
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Mark;
    EEBMKind Kind;
    const TCHAR* Place;
    const TCHAR* Word;
    EBMBook::EStation Relay;
    double Height; // cm above the supported ring
};
inline constexpr FBird Flock[]={
    {TEXT("ink"),TEXT("Ink"),TEXT("EBM_BOUND=resource.log_a"),EEBMKind::Tree,
     TEXT("the fallen log"),TEXT("PLEASE"),EBMBook::EStation::Mill,203.},
    {TEXT("zip"),TEXT("Zip"),TEXT("EBM_BOUND=resource.stone_a"),EEBMKind::Rock,
     TEXT("the grey stone"),TEXT("WRITE"),EBMBook::EStation::Clinic,252.},
    {TEXT("skim"),TEXT("Skim"),TEXT("EBM_BOUND=resource.scrap_c"),EEBMKind::Scrap,
     TEXT("the scrap pile"),TEXT("BACK"),EBMBook::EStation::Shop,328.}
};
inline constexpr int32 Count=int32(UE_ARRAY_COUNT(Flock));
inline constexpr double Wait=1.65;
inline constexpr double CallRadius=84.;
inline constexpr double CatchRadius=96.;
inline int32 Saved(const UEBMJourney& Run,bool AirOnly=false)
{
    int32 N=0;
    for(const auto& Spec:Flock) N+=Run.Get(Page,Spec.Id)>(AirOnly?1:0);
    return N;
}
inline bool Active(const UEBMJourney& Run)
{
    return Run.Get(Page,TEXT("start"))==1 && !Run.Get(Page,TEXT("end")) && !Run.Get(Page,TEXT("rest"));
}
AEBMNode* Site(AEBMCharacter& H,int32 Index);
bool BringHome(AEBMCharacter& Hero,UEBMJourney& Run,int32 Index,bool Air,FString& Note);
}
