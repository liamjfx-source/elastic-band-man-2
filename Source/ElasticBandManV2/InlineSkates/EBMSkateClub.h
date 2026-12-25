#pragma once
#include "../Workshop/EBMWorkshop.h"
#include "EBMInlineSkates.h"

namespace EBMSkate
{
inline constexpr const TCHAR* Club=TEXT("skateclub");
inline constexpr const TCHAR* Pair=TEXT("Inline skates");
inline constexpr const TCHAR* Livery[]={TEXT("Comet red"),TEXT("Seaglass"),TEXT("Sunflower")};
inline constexpr int32 Price=22;
inline constexpr int32 Block=10; // metres
inline constexpr int32 Finish=2000;
inline int32 Colour(const UEBMJourney& Game){return int32(Game.Get(Club,TEXT("colour")))-1;}
inline int32 Badges(int32 Metres){return int32(Metres>=100)+int32(Metres>=500)+int32(Metres>=Finish);}
inline bool Equipped(const AEBMCharacter& H,const UEBMJourney& Game)
{
    const int32 Paint=Colour(Game);
    return Game.Writable() && Game.Get(Club,TEXT("wear"))==1 && Paint>=0 &&
        Paint<int32(UE_ARRAY_COUNT(Livery)) && H.Inventory.FindRef(Pair)==1;
}
bool Record(AEBMCharacter& H,UEBMJourney& Game);
}
