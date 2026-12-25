#include "EBMReclaim.h"
#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h")
#include "../Workshop/EBMWorkshop.h"
#include "../EBMProgression.h"
#include "Engine/World.h"
#if __has_include("../HomeKeys/EBMHomeKeys.h")
#include "../HomeKeys/EBMHomeKeys.h"
#define EBM_RECLAIM_HOUSE 1
#endif

namespace EBMReclaim
{
using EBMBook::FContext;
using EBMBook::FView;
using EBMBook::EStation;

bool PrivateBench(AEBMCharacter& H)
{
#if defined(EBM_RECLAIM_HOUSE)
    return UEBMHomeKeys::AtBench(H);
#else
    return false;
#endif
}

namespace Mill
{
struct FLane
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Work;
    const TCHAR* Raw;
    const TCHAR* Product;
    const TCHAR* Meter;
    const TCHAR* Carry;
    EEBMSkill Skill;
    int32 XP;
};
static constexpr FLane Lines[]={
    {TEXT("melt"),TEXT("Closed furnace"),TEXT("The furnace melts iron ore. A mould cools it into useful metal."),
        Ore,TEXT("Metal"),TEXT("vein"),TEXT("craft"),EEBMSkill::Crafting,18},
    {TEXT("press"),TEXT("Plastic recycler"),TEXT("The recycler washes and shreds old casings. Its press makes a clean sheet."),
        Case,TEXT("Plastic"),TEXT("yard"),TEXT("sort"),EEBMSkill::Salvaging,16}
};

static int32 Index(const FString& Topic)
{
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Lines));++I) if(Topic==Lines[I].Id) return I;
    return INDEX_NONE;
}

struct FBatch
{
    bool Ready=false,Home=false;
    int32 Units=0,Spare=0,XP=0;
    int64 Carry=0;
    FString Why;
    FString Label(const FLane& Line,int32 Lots) const
    {
        return FString::Printf(TEXT("%d %s  to  %d %s    /    +%d XP"),2*Lots,Line.Raw,Units,Line.Product,XP);
    }
};

static FBatch Quote(const FContext& C,const FLane& Line,int32 N)
{
    FBatch B;
    if((N!=1 && N!=5) || !Enabled() || !C.Hero.XP.IsValidIndex(int32(Line.Skill)) ||
       UEBMJourney::Find(C.Hero)!=&C.Session)
    {
        B.Why=TEXT("Open this adventure again.");
        return B;
    }
    // Use the existing workshop carry so 5 lots and 5 single conversions
    // give identical output at the same skill level and starting remainder.
    const int32 Rate=EBMProgression::EfficiencyBonusBasisPoints(C.Hero.Level(Line.Skill))/4;
    const int64 Total=C.Session.Get(EBMWorkshop::Page,Line.Carry)+int64(N)*Rate;
    B.Spare=int32(Total/10000);
    B.Carry=Total%10000;
    B.Units=N+B.Spare;
    const auto Before=EBMProgression::ClampXp(C.Hero.XP[int32(Line.Skill)]);
    B.XP=int32(EBMProgression::AwardXp(Before,N*Line.XP)-Before);
    const int32 Have=C.Hero.Inventory.FindRef(Line.Raw);
    const bool Shop=C.At(EStation::Bench);
    B.Home=!Shop && C.Session.Get(Page,TEXT("kit")) && PrivateBench(C.Hero);
    if(!C.Session.Writable()) B.Why=TEXT("This adventure is read only.");
    else if(Have<2*N) B.Why=FString::Printf(TEXT("Find %d more %s."),2*N-Have,Line.Raw);
    else if(C.Hero.Inventory.FindRef(Line.Product)>MAX_int32-B.Units)
        B.Why=TEXT("Use or sell some of the finished material first.");
    else if(!Shop && !B.Home) B.Why=C.Route(EStation::Bench);
    else if(!EBMBook::Ready(C.Hero)) B.Why=TEXT("Stand still and wait until it is safe.");
    else B.Ready=true;
    return B;
}

static void Machine(const FContext& C,FView& V)
{
    V.Heading=TEXT("My workshop");
    const bool Owned=C.Session.Get(Page,TEXT("kit"))!=0;
    const bool Beside=PrivateBench(C.Hero);
    V.Text=Owned?TEXT("You own a portable furnace and recycler. Use them at any workbench you built."):
                 TEXT("The public machines are free. Get a portable pair for your own workbenches if you like.");
    V.Detail=FString::Printf(TEXT("You have \u00a3%d. %s"),C.Hero.Money,
        Owned?TEXT("Your set is paid for."):TEXT("Both machines together cost \u00a365 once."));
    if(!Beside) V.Hint=TEXT("Build a bench from 3 timber and 2 metal. Then stand next to it.");
    else if(Owned) V.Hint=TEXT("Go back and pick a machine to start.");
    else if(C.Hero.Money<KitCost) V.Hint=TEXT("Save up by filling orders. The public workshop is always free.");
    else if(C.Session.Writable()) V.Offer(TEXT("install"),TEXT("Buy both machines for \u00a365"),true);
}

static FString Install(const FContext& C)
{
    if(!PrivateBench(C.Hero)) return TEXT("Stand by a bench you built first.");
    EBMJourney::FChange T(C.Hero);
    T.Claim(Page,TEXT("kit"));
    T.Spend(KitCost);
    T.Train(EEBMSkill::Construction,44);
    T.Emit(TEXT("Install"),TEXT("Portable machines"));
    if(!T.Commit()) return T.Reason();
    Pulse(C.Hero,0,0,true);
    return TEXT("Both machines are yours. Use them at any of your benches.");
}
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    using namespace Mill;
    V.Tag=TEXT("WOODLAND   /   MATERIALS");
    if(!Enabled()){V.Heading=TEXT("Machines are switched off.");return;}
    const auto& Bag=C.Hero.Inventory;
    if(Topic.IsEmpty())
    {
        V.Heading=TEXT("Make new materials");
        V.Text=TEXT("Get iron ore from rocks and old casings from scrap. A sieve or magnet helps. Use the machines for free at the public workbench.");
        V.Detail=FString::Printf(TEXT("%d iron ore    /    %d old casings    /    %d river opals"),
            Bag.FindRef(Ore),Bag.FindRef(Case),Bag.FindRef(Opal));
        V.Hint=PrivateBench(C.Hero) && C.Session.Get(Page,TEXT("kit"))?
            FString(TEXT("Your portable machines are ready.")):C.Route(EStation::Bench);
        for(const auto& L:Lines) V.Link(L.Id,L.Name);
        V.Link(TEXT("finds"),TEXT("Finding a river opal"));
#if defined(EBM_RECLAIM_HOUSE)
        if(C.Hero.FindComponentByClass<UEBMHomeKeys>() || C.Session.Get(Page,TEXT("kit")))
            V.Link(TEXT("home"),TEXT("Machines for my bench"));
#endif
        return;
    }
    if(Topic==TEXT("home")){Machine(C,V);return;}
    if(Topic==TEXT("finds"))
    {
        const int64 Stones=C.Session.Get(Page,TEXT("vein"));
        const int32 Left=OpalRate-int32(Stones%OpalRate);
        const int32 Rate=Bag.FindRef(EBMWorkshop::Sieve)>0?2:1;
        V.Heading=TEXT("A glint in the river stones");
        V.Text=TEXT("Tiny rainbows hide in some rocks. Keep gathering stone. Collect enough and you will always find a river opal.");
        V.Detail=FString::Printf(TEXT("Found %lld so far. Up to %d more stone for the next one."),
            static_cast<long long>(Stones/OpalRate),(Left+Rate-1)/Rate);
        V.Hint=TEXT("Make a brooch with an opal and a piece of metal. See Workshop recipes and Paid orders.");
        return;
    }
    const int32 I=Index(Topic);
    if(I==INDEX_NONE){V.Heading=TEXT("Pick a machine");return;}
    const auto& L=Lines[I];
    const auto One=Quote(C,L,1);
    const auto Five=Quote(C,L,5);
    V.Heading=L.Name;
    V.Text=L.Work;
    V.Detail=FString::Printf(TEXT("%d %s in your bag.   %s   +%d XP\n%lld batches so far. %s"),
        Bag.FindRef(L.Raw),L.Raw,*EBMWorkshop::NameOf(L.Skill),One.XP,static_cast<long long>(C.Session.Get(Page,L.Id)),
        One.Spare?TEXT("Next batch includes an extra."):TEXT("Two pieces make one."));
    if(One.Ready)
    {
        V.Hint=One.Home?TEXT("At your own bench. No fee."):TEXT("Public workshop. No fee.");
        V.Offer(TEXT("one"),One.Label(L,1),true);
        if(Five.Ready) V.Offer(TEXT("five"),Five.Label(L,5),true);
    }
    else V.Hint=One.Why;
}

FString Use(const FContext& C,const FString& Topic,const FString& Id)
{
    using namespace Mill;
    if(!Enabled() || UEBMJourney::Find(C.Hero)!=&C.Session || !EBMBook::Ready(C.Hero))
        return TEXT("Come back on foot when it is safe.");
    if(Topic==TEXT("home") && Id==TEXT("install")) return Install(C);
    const int32 I=Index(Topic);
    if(I==INDEX_NONE || (Id!=TEXT("one") && Id!=TEXT("five"))) return TEXT("Choose a batch again.");
    const auto& L=Lines[I];
    const int32 N=Id==TEXT("five")?5:1;
    const auto B=Quote(C,L,N);
    if(!B.Ready) return B.Why;
    EBMJourney::FChange T(C.Hero);
    T.Use(L.Raw,N*2);
    T.Give(L.Product,B.Units);
    T.Set(EBMWorkshop::Page,L.Carry,B.Carry);
    T.Increase(Page,L.Id,N);
    T.Train(L.Skill,L.XP*N);
    T.Emit(TEXT("Process"),L.Product,B.Units);
    if(!T.Commit()) return T.Reason();
    Pulse(C.Hero,I,N,B.Home);
    return FString::Printf(TEXT("Made %d %s. You earned %d %s XP."),B.Units,L.Product,B.XP,*EBMWorkshop::NameOf(L.Skill));
}
}
#if defined(EBM_RECLAIM_HOUSE)
#undef EBM_RECLAIM_HOUSE
#endif
#endif

