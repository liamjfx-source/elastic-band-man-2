#pragma once
#include "EBMDeepTime.h"
#include "../Workshop/EBMWorkshop.h"
#include "Misc/DateTime.h"

namespace EBMDig
{
inline constexpr const TCHAR* Page=TEXT("deeptime");
inline constexpr const TCHAR* Personal=TEXT("Excavation kit");
inline constexpr const TCHAR* Mark=TEXT("EBM_EXCAVATION");
inline constexpr int32 Layers=3,RestSeconds=48;

struct FPlot
{
    const TCHAR* Near;
    EEBMKind Source;
    const TCHAR* Where;
    const TCHAR* Label;
    const TCHAR* Material;
    const TCHAR* Find;
    const TCHAR* Detail;
    const TCHAR* Row;
    const TCHAR* Due;
    const TCHAR* Fossil;
};
inline constexpr FPlot Sites[]={
    {TEXT("EBM_BOUND=resource.stone_a"),EEBMKind::Rock,TEXT("the grey stone"),TEXT("Slate shelf"),
     TEXT("Stone"),TEXT("Spiral shell"),TEXT("A sea once covered the slate. Count the little chambers on the shell."),
     TEXT("slate"),TEXT("stoneDue"),TEXT("shell")},
    {TEXT("EBM_BOUND=resource.log_b"),EEBMKind::Tree,TEXT("the second fallen log"),TEXT("Leaf bank"),
     TEXT("Stone"),TEXT("Fern print"),TEXT("Every thin line on this stone was once part of a leaf."),
     TEXT("loam"),TEXT("leafDue"),TEXT("fern")},
    {TEXT("EBM_BOUND=resource.scrap_b"),EEBMKind::Scrap,TEXT("the old scrap pile"),TEXT("Buried track"),
     TEXT("Scrap metal"),TEXT("Dragonfly wing"),TEXT("Under an old track is a much older wing. Look for its tiny veins."),
     TEXT("rail"),TEXT("railDue"),TEXT("wing")}
};
inline constexpr int32 Count=int32(UE_ARRAY_COUNT(Sites));
inline int32 Found(const UEBMJourney& Game)
{
    int32 Value=0;
    for(const auto& Spec:Sites) Value+=Game.Get(Page,Spec.Fossil)!=0;
    return Value;
}
inline bool Field(const UEBMJourney& Game)
{
    return Game.Writable() && Game.Get(Page,TEXT("kit"))>0 && !Game.Get(Page,TEXT("packed"));
}
inline int64 TimeNow(){return FDateTime::UtcNow().ToUnixTimestamp();}
inline int32 Wait(const UEBMJourney& Game,const FPlot& S)
{
    // A change to the local clock cannot strand an offline plot for years.
    const int64 Left=Game.Get(Page,S.Due)-TimeNow();
    return Left>0 && Left<=RestSeconds?int32(Left):0;
}
inline int32 Depth(const UEBMJourney& Game,const FPlot& S)
{
    return int32(Game.Get(Page,S.Row));
}
bool Excavate(AEBMCharacter& Hero,UEBMJourney& Game,int32 Index,AEBMNode& Node,FString& Message);
}
