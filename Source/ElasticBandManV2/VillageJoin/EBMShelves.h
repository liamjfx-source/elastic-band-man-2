#pragma once
#include "../Storybook/EBMStorybook.h"

namespace EBMVillage
{
struct FShelf
{
    const TCHAR* Key;
    const TCHAR* Label;
    const TCHAR* Description;
};
inline constexpr FShelf Shelves[]={
    {TEXT("@stories"),TEXT("Stories and friends"),TEXT("Follow a letter, meet your neighbours or bring a friend along.")},
    {TEXT("@tools"),TEXT("Workshop and trade"),TEXT("Make something, shop or take an order.")},
    {TEXT("@gear"),TEXT("Gear and discoveries"),TEXT("Choose equipment and see the finds you have kept.")},
    {TEXT("@home"),TEXT("Camp and homes"),TEXT("Set up your own work area or check the local listings.")},
    {TEXT("@outside"),TEXT("Out and about"),TEXT("See what is happening beyond your tent.")}
};

inline const FShelf* FindShelf(const FString& Name)
{
    for(const auto& S:Shelves) if(Name==S.Key) return &S;
    return nullptr;
}

inline const FShelf& ShelfFor(const FString& Id)
{
    if(Id==TEXT("letter") || Id==TEXT("press") || Id==TEXT("friends") ||
       Id==TEXT("companions") || Id==TEXT("festival")) return Shelves[0];
    if(Id==TEXT("bench") || Id==TEXT("counter") || Id==TEXT("orders") || Id==TEXT("work")) return Shelves[1];
    if(Id==TEXT("kit") || Id==TEXT("finds")) return Shelves[2];
    if(Id==TEXT("homes") || Id==TEXT("furniture")) return Shelves[3];
    // Later registered activities remain reachable without editing the menu.
    return Shelves[4];
}

bool Available(const EBMBook::FContext& C,const FString& Id);
FString Unfinished(const EBMBook::FContext& C);
}

