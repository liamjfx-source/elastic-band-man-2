#pragma once
#include "EBMTrailFriends.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"

namespace EBMTrail
{
using namespace EBMBook;
using namespace EBMJourney;
constexpr const TCHAR* Page=TEXT("companions");
struct FFriend
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Item;
    const TCHAR* Finds;
    EEBMKind Kind;
};
inline constexpr FFriend Friends[]={
    {TEXT("pip"),TEXT("Pip"),TEXT("Logs"),TEXT("a tree"),EEBMKind::Tree},
    {TEXT("mica"),TEXT("Mica"),TEXT("Scrap metal"),TEXT("scrap"),EEBMKind::Scrap},
    {TEXT("sola"),TEXT("Sola"),TEXT("Stone"),TEXT("a rock"),EEBMKind::Rock}
};
inline int32 Bit(int32 I){return 1<<I;}
}

