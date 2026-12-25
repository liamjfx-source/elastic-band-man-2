#include "EBMSportsDay.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"
#include "../VillageJoin/EBMShelves.h"
#include "../InlineSkates/EBMInlineSkates.h"
#include "../HopStick/EBMHopStick.h"
#include "../RideClub/EBMRideClub.h"
#include "../MeadowGolf/EBMMeadowRound.h"
#include "../CopperMX/EBMCopperMeet.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMSportsDay
{
using EBMBook::FContext;
using EBMBook::FView;
namespace Club
{
struct FGame {const TCHAR* Key;const TCHAR* Name;};
constexpr FGame Events[]={
    {TEXT("skateclub"),TEXT("Wheel Club   /   Inline skates")},
    {TEXT("hopper"),TEXT("Hop Club   /   Pogo stick")},
    {TEXT("rideclub"),TEXT("Ride Club   /   Bikes and boards")},
    {TEXT("meadow"),TEXT("Meadow Golf   /   Three flags")},
    {TEXT("coppermx"),TEXT("Copper MX   /   Dirt bike")}
};
enum : int32 { Wheels, Hop, Street, Golf, Copper };

struct FBook
{
    int32 Skate=0,Land=0,Bends=0,Holes=0;
    int64 Lap=0;
    explicit FBook(const UEBMJourney& G)
    {
        Skate=int32(G.Get(TEXT("skateclub"),TEXT("metres")));
        Land=int32(G.Get(TEXT("hopper"),TEXT("landings")));
        for(const TCHAR* Bike:{TEXT("deck.pairs"),TEXT("step.pairs"),TEXT("jump.pairs"),TEXT("trail.pairs")})
            Bends+=int32(G.Get(TEXT("rideclub"),Bike));
        for(int32 I=0;I<3;++I)Holes+=int32(G.Get(TEXT("meadow"),EBMMeadow::Best(I))>0);
        Lap=G.Get(TEXT("coppermx"),TEXT("best"));
    }
    int32 Stars() const
    {
        return int32(Skate>=100)+int32(Land>=3)+int32(Bends>=1)+int32(Holes>=1)+int32(Lap>0);
    }
    FString Banner() const
    {
        const int32 N=Stars();
        if(N==5)return TEXT("Five-star all-rounder");
        if(N>=3)return FString::Printf(TEXT("Sports Day champion   /   %d stars"),N);
        return FString::Printf(TEXT("%d of 3 stars for Sports Day champion"),N);
    }
};

static int32 Equipped(AEBMCharacter& H)
{
    if(auto* A=AEBMCopperMX::Find(H);A && A->Event()->Same(H))return Copper;
    const auto* G=UEBMJourney::Find(H);
    if(G && G->Get(TEXT("skateclub"),TEXT("wear")))return Wheels;
    if(UEBMHopStick::Chosen(H))return Hop;
    if(UEBMRideClub::Chosen(H)!=INDEX_NONE)return Street;
    return INDEX_NONE;
}
}

bool Enabled()
{
    static const bool Selected=FParse::Param(FCommandLine::Get(),TEXT("EBMSportsDay"));
    return Selected;
}
bool Member(const FString& Id)
{
    for(const auto& Sport:Club::Events)if(Id==Sport.Key)return true;
    return false;
}
bool Open(const FContext& C)
{
    if(!Enabled())return false;
    if(Club::Equipped(C.Hero)!=INDEX_NONE || Club::FBook(C.Session).Stars())return true;
    for(const auto& Sport:Club::Events)
        if(EBMVillage::Available(C,Sport.Key))return true;
    return false;
}
bool OnFoot(AEBMCharacter& H)
{
    return !Enabled() || Club::Equipped(H)==INDEX_NONE;
}
bool ShotUnderway(AEBMCharacter& H)
{
    if(!Enabled())return false;
    auto* Site=AEBMMeadowGolf::Find(H);
    const auto* R=Site?Site->Card(H):nullptr;
    if(!R)return false;
    using E=EBMMeadow::EPlay;
    return R->Stage==E::Meter || R->Stage==E::Swing || R->Stage==E::Rolling ||
           R->Stage==E::Flight || (R->Stage==E::Holed && !R->bScored);
}
bool Admit(const FContext& C,const FString& Id)
{
    if(!Enabled() || !Member(Id))return true;
    if(ShotUnderway(C.Hero))return Id==Club::Events[Club::Golf].Key;
    const int32 Owner=Club::Equipped(C.Hero);
    return Owner==INDEX_NONE || Id==Club::Events[Owner].Key;
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const Club::FBook Card(C.Session);
    V.Tag=TEXT("Sports Day");
    V.Heading=Card.Banner();
    if(Topic==TEXT("scores"))
    {
        V.Text=TEXT("Earn one star in each event. Try any three to become champion.");
        V.Detail=FString::Printf(TEXT("Skate %d/100 m     Land %d/3 hops     Bend pairs %d/1"),
            Card.Skate,Card.Land,Card.Bends);
        V.Hint=Card.Lap?FString::Printf(TEXT("Golf %d/3 holes     Copper MX best %.2f s"),Card.Holes,double(Card.Lap)/1000.):
            FString::Printf(TEXT("Golf %d/3 holes     Copper MX   Finish a lap"),Card.Holes);
        V.Text+=TEXT(" A single golf hole earns a star.");
        return;
    }
    const int32 Current=Club::Equipped(C.Hero);
    V.Text=TEXT("Visit a club to make or buy kit, or play at a course you have reached.");
    V.Hint=TEXT("Try a wide S on a board or bike for your first turning star.");
    if(ShotUnderway(C.Hero))
    {
        V.Text=TEXT("Finish your golf shot or record your score before changing sports.");
        V.Hint=TEXT("Return to the course to keep playing.");
    }
    else if(Current!=INDEX_NONE)
    {
        const bool Trial=Current==Club::Copper;
        V.Text=FString(TEXT("Active   /   "))+Club::Events[Current].Name;
        V.Hint=Trial?TEXT("Returning the loan bike ends this attempt."):TEXT("Pack your kit to switch sports.");
        V.Offer(FString::Printf(TEXT("pack%d"),Current),Trial?TEXT("Return the loan bike"):TEXT("Pack my kit"),Trial);
    }
    for(const auto& Event:Club::Events)
        if(Admit(C,Event.Key) && EBMVillage::Available(C,Event.Key))V.Link(Event.Key,Event.Name);
    V.Link(TEXT("scores"),TEXT("My stars and records"));
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    auto& H=C.Hero;
    const int32 Kit=Club::Equipped(H);
    if(!Enabled() || !Topic.IsEmpty() || Kit==INDEX_NONE || !EBMBook::Ready(H) ||
       UEBMJourney::Find(H)!=&C.Session || Action!=FString::Printf(TEXT("pack%d"),Kit) ||
       ShotUnderway(H))return TEXT("Check your kit again when you are standing still.");
    bool Packed=false;
    switch(Kit)
    {
    case Club::Wheels:
    {
        EBMJourney::FChange T(H);
        if(!T.Ready() || T.Get(TEXT("skateclub"),TEXT("wear"))!=1 ||
           T.Items(TEXT("Inline skates"))!=1)return TEXT("Check your skates first.");
        T.Set(TEXT("skateclub"),TEXT("wear"),0);
        if(!T.Commit())return T.Reason();
        Packed=true;
        break;
    }
    case Club::Hop:Packed=UEBMHopStick::Select(H,false);break;
    case Club::Street:Packed=UEBMRideClub::Select(H,INDEX_NONE);break;
    case Club::Copper:
        if(auto* Track=AEBMCopperMX::Find(H))Packed=Track->Return(H);
        break;
    default:break;
    }
    return Packed?TEXT("Ready to walk or try a new sport."):TEXT("Keep still and try again.");
}

static EBMBook::FRegister SportsSection({Desk,TEXT("Sports Day   /   Clubs and scorecard"),136,&Show,&Use});
}
