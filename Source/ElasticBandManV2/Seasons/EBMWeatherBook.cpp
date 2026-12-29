#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMSeasonWeather.h"
#include "EBMSeasonTable.h"
#include "../Environment/EBMDayNightCycle.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "EngineUtils.h"

namespace EBMSeasons::Book
{
using namespace EBMBook;
static AEBMDayNightCycle* Daylight(AEBMCharacter& Hero)
{
    AEBMDayNightCycle* Clock=nullptr;
    for(TActorIterator<AEBMDayNightCycle> It(Hero.GetWorld());It;++It)
    {
        if(!It->IsActorTickEnabled()) continue;
        if(Clock) return nullptr;
        Clock=*It;
    }
    return Clock;
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto Date=FDateTime::UtcNow();
    const auto Time=Season(Date);
    V.Tag=FString(TEXT("OUTDOORS   /   "))+Name(Time);
    auto* Clock=Daylight(C.Hero);
    const auto* Field=Clock?Clock->FindComponentByClass<UEBMSeasonWeather>():nullptr;
    if(!Field || !Field->Running())
    {
        V.Heading=TEXT("The weather station");
        V.Text=TEXT("There is no local forecast here. You can explore in any weather.");
        return;
    }
    const double Hour=Clock->GetHour();
    const auto Now=Read(Date,Hour);
    const int32 Minutes=FMath::FloorToInt(Hour*60.);
    V.Heading=FString::Printf(TEXT("%02d:%02d   /   %s"),Minutes/60,Minutes%60,Now.Outlook());
    V.Text=Time==ETime::Autumn?TEXT("Watch for copper and gold leaves turning in the wind."):
           Time==ETime::Winter?TEXT("Look for snow resting on open ground and little stars falling through the air."):
           Time==ETime::Spring?TEXT("Look for the pink petals tumbling along the streets."):
           TEXT("A summer shower can be over before you finish a trip.");
    V.Detail=TEXT("Coming up in game time");
    for(int32 Step=1;Step<=3;++Step)
    {
        const int32 At=((Now.Slot+Step)%12)*2;
        const auto Next=Read(Date,At+.25);
        V.Detail+=FString::Printf(TEXT("\n%02d:00   /   %s"),At,Next.Outlook());
    }
    V.Hint=TEXT("It is safe to go outside. Showers change the view only.");
}

static FString Use(const FContext&,const FString&,const FString&){return {};}
static FRegister Forecast({TEXT("forecast"),TEXT("Outdoors   /   Weather forecast"),108,&Show,&Use});
}
#endif

