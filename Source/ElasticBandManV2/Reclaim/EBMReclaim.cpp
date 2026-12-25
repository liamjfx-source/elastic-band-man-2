#include "EBMReclaim.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h")
#include "../Workshop/EBMWorkshop.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMReclaim
{
bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMReclaim"));
    return On && EBMJourney::Enabled();
}

namespace Receipt
{
using EBMJourney::FInventory;
using EBMJourney::FChange;
static constexpr int64 Limit=MAX_int64/8;

static bool Needs(const FInventory& Bag)
{
    return Bag.FindRef(Ore)>0 || Bag.FindRef(Case)>0 || Bag.FindRef(Opal)>0 || Bag.FindRef(Brooch)>0;
}

static bool Valid(const FEBMProgressPage& P,const FInventory& Bag)
{
    const int64 Vein=P.Read(TEXT("vein")),Yard=P.Read(TEXT("yard"));
    const int64 Melt=P.Read(TEXT("melt")),Press=P.Read(TEXT("press"));
    const int64 Kit=P.Read(TEXT("kit"));
    if(Vein<0 || Yard<0 || Vein>Limit || Yard>Limit || Melt<0 || Press<0 ||
        Melt>Vein/(SourceRate*2) || Press>Yard/(SourceRate*2) || Kit<0 || Kit>1) return false;
    const int32 Fields=int32(Vein>0)+int32(Yard>0)+int32(Melt>0)+int32(Press>0)+int32(Kit>0);
    if(!Fields || P.Values.Num()!=Fields) return false;
    // Sales can reduce the bag below production. A spare crafted brooch
    // can accompany one original, but both need a real opal discovery.
    return Bag.FindRef(Ore)<=Vein/SourceRate-2*Melt &&
           Bag.FindRef(Case)<=Yard/SourceRate-2*Press &&
           int64(Bag.FindRef(Opal))+(int64(Bag.FindRef(Brooch))+1)/2<=Vein/OpalRate;
}

static void Gather(FChange& T,const EBMJourney::FFact& F)
{
    if(!Enabled() || F.Verb!=TEXT("Gather") || F.Count<=0 || F.Count>2 || !T.Ready()) return;
    const bool Rock=F.Subject==TEXT("Stone");
    if(!Rock && F.Subject!=TEXT("Scrap metal")) return;
    const auto* H=T.Hero();
    const auto* N=IsValid(H)?H->Target.Get():nullptr;
    if(!IsValid(N) || N->GetWorld()!=H->GetWorld() || N->HP<=0 || N->bDepleted ||
       N->Kind!=(Rock?EEBMKind::Rock:EEBMKind::Scrap)) return;
    const auto* Key=Rock?TEXT("vein"):TEXT("yard");
    const auto* Raw=Rock?Ore:Case;
    const int64 Before=T.Get(Page,Key);
    const int64 Earned=F.Count*(T.Items(Rock?EBMWorkshop::Sieve:EBMWorkshop::Magnet)>0?2:1);
    if(Before<0 || Before>Limit-Earned) return;
    const int64 After=Before+Earned;
    const int32 Parts=int32(After/SourceRate-Before/SourceRate);
    const int32 Gems=Rock?int32(After/OpalRate-Before/OpalRate):0;
    // A capped new stack must not reject an old glass, rubber or letter
    // event on the same native action. Leave this meter alone in that case.
    if(T.Items(Raw)>MAX_int32-Parts || T.Items(Opal)>MAX_int32-Gems) return;
    T.Set(Page,Key,After);
    if(Parts) T.Give(Raw,Parts);
    if(Gems) T.Give(Opal,Gems);
}

// Register even when the new gameplay switch is off. Save inspection
// must still understand the extra bag entries and prior machine receipts.
static EBMJourney::FRegistration Read({Page,1,&Valid,nullptr,&Gather,&Needs});
}

FPocket::FPocket(const AEBMCharacter& H)
{
    if(!Enabled()) return;
    Iron=H.Inventory.FindRef(Ore);
    Shell=H.Inventory.FindRef(Case);
    Stone=H.Inventory.FindRef(Opal);
}

bool FPocket::Tell(AEBMCharacter& H,const TCHAR* Item,int32 Count,const TCHAR* Found) const
{
    if(!Enabled()) return false;
    FString Extra;
    const auto Add=[&](const TCHAR* Name,int32 Old)
    {
        const int32 Plus=H.Inventory.FindRef(Name)-Old;
        if(Plus>0) Extra+=FString::Printf(TEXT("   +%d %s"),Plus,Name);
    };
    Add(Opal,Stone);
    Add(Ore,Iron);
    Add(Case,Shell);
    if(Extra.IsEmpty()) return false;
    if(Found) Extra+=FString::Printf(TEXT("   +1 %s"),Found);
    H.Notify(FString::Printf(TEXT("+%d %s%s"),Count,Item,*Extra));
    return true;
}
}
#endif

