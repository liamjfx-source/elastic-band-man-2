#pragma once
#include "EBMNightRoute.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "Engine/World.h"

namespace EBMNight
{
using namespace EBMBook;
using namespace EBMJourney;
constexpr const TCHAR* Page=TEXT("nightline");
constexpr int32 Full=63;
struct FStop
{
    const TCHAR* Id;
    const TCHAR* Shape;
    const TCHAR* Story;
    FLinearColor Ink;
};
inline const FStop Stops[]={
    {TEXT("works"),TEXT("Gear"),TEXT("The engineers saved one ring of the first engine. The little teeth make a path you can trace."),{.12f,.64f,1.f}},
    {TEXT("market"),TEXT("Flower"),TEXT("A stallholder folded a flower from a receipt. The city made it tall enough to see from a cab."),{1.f,.24f,.66f}},
    {TEXT("clinic"),TEXT("Heart"),TEXT("The night nurse drew a heart. It points towards the families waiting downstairs."),{1.f,.43f,.17f}},
    {TEXT("exchange"),TEXT("Hourglass"),TEXT("A clockmaker joined two triangles to remember the people waiting for the last ride."),{.32f,.32f,1.f}},
    {TEXT("harbour"),TEXT("Sail"),TEXT("The first ferry had a sail like this. When a child got home, the ferryman dipped it once."),{.12f,1.f,.68f}},
    {TEXT("crown"),TEXT("Star"),TEXT("People at the top of the city drew a star to bring everyone together."),{1.f,.72f,.21f}}
};
constexpr int32 Count=UE_ARRAY_COUNT(Stops);

struct FPlace
{
    FTransform Stand;
    FString Name;
    bool Here=false;
};
inline bool Read(const AEBMCharacter& H,int32 I,FPlace& Data)
{
    return I>=0 && I<Count && H.FindComponentByClass<UEBMNightRoute>() &&
        UEBMSkyTaxiService::Signal(H,FName(Stops[I].Id),Data.Stand,Data.Name,Data.Here);
}
inline int32 Index(FName Key)
{
    for(int32 I=0;I<Count;++I) if(Key==FName(Stops[I].Id)) return I;
    return INDEX_NONE;
}
inline int32 Lit(const UEBMJourney& Run){return int32(Run.Get(Page,TEXT("lit")));}
inline int32 Finish(const UEBMJourney& Run){return int32(Run.Get(Page,TEXT("look")));}
}

