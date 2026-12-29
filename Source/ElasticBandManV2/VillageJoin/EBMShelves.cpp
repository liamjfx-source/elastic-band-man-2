#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../HomeKeys/EBMListings.h")
#include "EBMShelves.h"
#include "../EBMWorld.h"
#include "../Neighbours/EBMNeighbours.h"
#include "../HomeKeys/EBMListings.h"
#include "../TrailFriends/EBMTrailFriends.h"
#include "../Environment/EBMDayNightCycle.h"
#include "../Seasons/EBMSeasonWeather.h"
#include "../FestivalBox/EBMFestivalBox.h"
#include "../GoodTurn/EBMGoodTurn.h"
#include "EngineUtils.h"
#if __has_include("../MeridianNight/EBMNightRoute.h")
#include "../MeridianNight/EBMNightRoute.h"
#endif
#if __has_include("../KitePost/EBMKitePost.h")
#include "../KitePost/EBMKitePost.h"
#endif

namespace EBMVillage
{
static bool Listings(const EBMBook::FContext& C)
{
    // A paid key can be read even if the building has streamed out. Never
    // infer a sale from a name, an address list or an unregistered doorway.
    for(const auto& Site:EBMHomes::Sites)
        if(EBMHomes::Owned(C.Session,Site.Id)) return true;
    for(TActorIterator<AEBMHomeSite> It(C.Hero.GetWorld());It;++It)
        if(EBMHomes::Address(C.Hero.GetWorld(),It->Listing.ToString())==*It) return true;
    return false;
}

static bool Forecast(AEBMCharacter& Hero)
{
    if(!UEBMSeasonWeather::Enabled()) return false;
    const UEBMSeasonWeather* Weather=nullptr;
    for(TActorIterator<AEBMDayNightCycle> It(Hero.GetWorld());It;++It)
    {
        if(!It->IsActorTickEnabled()) continue;
        if(Weather) return false;
        Weather=It->FindComponentByClass<UEBMSeasonWeather>();
        if(!Weather || !Weather->Running()) return false;
    }
    return Weather!=nullptr;
}

bool Available(const EBMBook::FContext& C,const FString& Id)
{
#if __has_include("../MeridianNight/EBMNightRoute.h")
    if(Id==TEXT("nightline")) return C.Hero.FindComponentByClass<UEBMNightRoute>()!=nullptr;
#endif
#if __has_include("../KitePost/EBMKitePost.h")
    if(Id==TEXT("kitepost")) return C.Hero.FindComponentByClass<UEBMKitePost>()!=nullptr;
#endif
    if(Id==TEXT("forecast")) return Forecast(C.Hero);
    if(Id==TEXT("friends")) return C.Hero.FindComponentByClass<UEBMNeighbours>()!=nullptr;
    if(Id==TEXT("cyclepost")) return UEBMGoodTurn::Board(C.Hero)!=nullptr;
    if(Id==TEXT("festival")) return C.Hero.FindComponentByClass<UEBMFestivalBox>()!=nullptr;
    if(Id==TEXT("companions"))
    {
        const auto* Pets=C.Hero.FindComponentByClass<UEBMTrailFriends>();
        return Pets && (Pets->Ready(0) || Pets->Ready(1) || Pets->Ready(2) ||
                        C.Session.Get(TEXT("companions"),TEXT("with"))!=0);
    }
    if(Id==TEXT("work") || Id==TEXT("homes") || Id==TEXT("furniture"))
    {
        if(!C.Hero.FindComponentByClass<UEBMHomeKeys>()) return false;
        return Id!=TEXT("homes") || Listings(C);
    }
    // Keep existing stories, direct shortcuts and future registered pages.
    return true;
}

FString Unfinished(const EBMBook::FContext& C)
{
    const auto& Session=C.Session;
    if((Session.Get(TEXT("cyclepost"),TEXT("damage")) || Session.Get(TEXT("cyclepost"),TEXT("bell"))) &&
        Available(C,TEXT("cyclepost"))) return TEXT("Out and about   /   Return a bell or fix a lamp for free.");
    if(Session.Get(TEXT("festival"),TEXT("active")) && Available(C,TEXT("festival")))
        return TEXT("Stories and friends   /   Your festival story is still open.");
    if(Session.Get(TEXT("companions"),TEXT("seen"))==7 && !Session.Get(TEXT("companions"),TEXT("medal")) &&
        Available(C,TEXT("companions"))) return TEXT("Stories and friends   /   Visit the tent for your Trail Club star.");
    return {};
}
}
#endif

