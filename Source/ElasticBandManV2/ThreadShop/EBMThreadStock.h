#pragma once
#include "EBMThreadShop.h"
#include "../Workshop/EBMWorkshop.h"
#include "../Workshop/EBMOpeningHours.h"

namespace EBMThread
{
inline constexpr const TCHAR* Page=TEXT("wardrobe");
inline constexpr const TCHAR* Slot[]={TEXT("hat"),TEXT("belt")};
struct FPiece
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Mesh;
    const TCHAR* Detail;
    int32 Cost;
    int32 Cloth;
    const TCHAR* Trim;
};
inline constexpr FPiece Goods[]={
    {TEXT("sunrise"),TEXT("Sunrise peak"),TEXT("Dawn"),
     TEXT("A curved sun peak striped in orange and gold."),8,1,TEXT("Rubber")},
    {TEXT("thicket"),TEXT("Leaf bucket hat"),TEXT("Fern"),
     TEXT("An upturned brim and two embroidered leaves."),11,2,TEXT("Plastic")},
    {TEXT("flurry"),TEXT("Snowbell hat"),TEXT("Berry"),
     TEXT("A ribbed berry hat with a woolly pompom."),14,3,TEXT("Rubber")},
    {TEXT("radio"),TEXT("Signal belt"),TEXT("Radio"),
     TEXT("A blue radio pouch with a tiny dial and a slide switch."),14,1,TEXT("Metal")},
    {TEXT("twig"),TEXT("Acorn pouch"),TEXT("Acorn"),
     TEXT("A round woodland bag with a tucked leaf clasp."),9,2,TEXT("Rubber")},
    {TEXT("orbit"),TEXT("Orbital pack"),TEXT("Orbit"),
     TEXT("Three illuminated orbits around a glass planet."),24,1,TEXT("Electronics")}
};
inline constexpr int32 Count=UE_ARRAY_COUNT(Goods);
inline constexpr int32 PerSlot=3;
static_assert(Count==2*PerSlot);
inline int32 Wearing(const AEBMCharacter& H,const UEBMJourney& Run,int32 K)
{
    const int64 Value=Run.Get(Page,Slot[K]);
    if(Value<=K*PerSlot || Value>(K+1)*PerSlot) return INDEX_NONE;
    const int32 I=int32(Value-1);
    return H.Inventory.FindRef(Goods[I].Name)==1 && Run.Get(Page,Goods[I].Id)==1?I:INDEX_NONE;
}
}

