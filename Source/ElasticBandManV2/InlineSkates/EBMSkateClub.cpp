#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMSkateClub.h"

namespace EBMSkate
{
using EBMBook::EStation;
using EBMBook::FContext;
using EBMBook::FView;

struct FPin {int32 Metres,Pounds;const TCHAR* Name;};
constexpr FPin Pins[]={{100,2,TEXT("First lap")},{500,5,TEXT("The long bend")},{Finish,10,TEXT("Road ribbon")}};

static bool NeedsPair(const EBMJourney::FInventory& Pack)
{
    return Pack.Contains(Pair);
}
static const TCHAR* Describe(const FString& Item)
{
    return Item==Pair?TEXT("Inline skates. Open Out and about in the Adventure Book to wear or pack them."):nullptr;
}

static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory& Pack)
{
    const int64 From=P.Read(TEXT("from")),Paint=P.Read(TEXT("colour"));
    const int64 Wear=P.Read(TEXT("wear")),Distance=P.Read(TEXT("metres"));
    return Pack.FindRef(Pair)==1 && (From==1 || From==2) && Paint>=1 && Paint<=3 &&
        Wear<=1 && Distance<=Finish && Distance%Block==0 &&
        P.Values.Num()==2+int32(Wear>0)+int32(Distance>0);
}

bool Record(AEBMCharacter& H,UEBMJourney& Game)
{
    if(UEBMJourney::Find(H)!=&Game || !Equipped(H,Game)) return false;
    EBMJourney::FChange T(H);
    const int32 Before=int32(T.Get(Club,TEXT("metres")));
    if(!T.Ready() || Before>=Finish) return false;
    const int32 Now=Before+Block;
    T.Set(Club,TEXT("metres"),Now);
    const FPin* Honour=nullptr;
    for(const auto& Medal:Pins) if(Now==Medal.Metres)
    {
        T.Pay(Medal.Pounds);
        T.Emit(TEXT("Skating"),Medal.Name);
        Honour=&Medal;
    }
    if(!T.Commit()) return false;
    if(Honour) H.Notify(FString::Printf(TEXT("%s! %d m on wheels. +\u00a3%d."),Honour->Name,Now,Honour->Pounds));
    return true;
}

static bool Table(const FContext& C)
{
    return C.At(EStation::Bench);
}

static bool Shop(const FContext& C)
{
    return C.At(EStation::Shop) && EBMWorkshop::Open(C.Hero.GetWorld());
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Game=C.Session;
    V.Tag=TEXT("WOODLAND   /   WHEEL CLUB");
    if(!Game.Get(Club,TEXT("from")))
    {
        const bool WantBench=Topic==TEXT("parts") || (Topic.IsEmpty() && Table(C));
        V.Heading=TEXT("Your first pair");
        V.Text=TEXT("Make a pair at the Woodland bench or buy one when the shop is open. They last forever.");
        V.Hint=C.Route(WantBench?EStation::Bench:EStation::Shop);
        if(C.At(EStation::Shop) && !Shop(C) && !WantBench) V.Hint=TEXT("Try the shop between 07:00 and 21:00 or make your own at the bench.");
        V.Detail=FString::Printf(TEXT("\u00a3%d in your pocket. Parts   Metal %d/1   Rubber %d/2   Timber %d/1"),
            C.Hero.Money,C.Hero.Inventory.FindRef(TEXT("Metal")),C.Hero.Inventory.FindRef(TEXT("Rubber")),
            C.Hero.Inventory.FindRef(TEXT("Timber")));
        if(Table(C)) V.Offer(TEXT("make"),TEXT("Make skates with 1 metal, 2 rubber and 1 timber"),true);
        else V.Link(TEXT("parts"),TEXT("Find the workbench"));
        const FString Buy=FString::Printf(TEXT("Buy skates for \u00a3%d"),Price);
        if(Shop(C)) V.Offer(TEXT("buy"),Buy,true);
        else V.Link(TEXT("shop"),FString::Printf(TEXT("Find the shop   /   \u00a3%d"),Price));
        return;
    }
    const bool Wear=Game.Get(Club,TEXT("wear"))!=0;
    const int32 Done=int32(Game.Get(Club,TEXT("metres")));
    if(Topic==TEXT("paint"))
    {
        V.Heading=TEXT("Change your colours");
        V.Text=TEXT("Free at the Woodland workbench. Both boots use the same finish.");
        V.Hint=C.Route(EStation::Bench);
        V.Detail=FString(TEXT("Colour   /   "))+Livery[Colour(Game)];
        if(Table(C))
            for(int32 I=0;I<3;++I)
                if(I!=Colour(Game)) V.Offer(FString::Printf(TEXT("finish%d"),I),Livery[I]);
        return;
    }
    if(Topic==TEXT("pins"))
    {
        V.Heading=TEXT("Your skating badges");
        V.Text=TEXT("Only steady rolling counts, in ten metre stretches. Save normally to keep your distance.");
        for(const auto& Pin:Pins)
            V.Detail+=FString::Printf(TEXT("%s   %s   %d m   +\u00a3%d\n"),Done>=Pin.Metres?TEXT("Won"):TEXT("Try"),
                Pin.Name,Pin.Metres,Pin.Pounds);
        V.Hint=TEXT("Each badge earns money and adds a light to both boots.");
        return;
    }
    V.Heading=FString::Printf(TEXT("%s   /   %s"),Livery[Colour(Game)],Wear?TEXT("Wearing"):TEXT("Packed"));
    V.Text=TEXT("Move to skate. Run for speed. Let go to slow down or turn back to brake. Your wheels tuck away on rough ground and for other actions.");
    V.Detail=FString::Printf(TEXT("On wheels   %d / %d m"),Done,Finish);
    for(const auto& Pin:Pins)
        if(Done<Pin.Metres){V.Hint=FString::Printf(TEXT("Next   %s in %d m"),Pin.Name,Pin.Metres-Done);break;}
    if(Done==Finish) V.Hint=TEXT("All three badges are yours.");
    V.Offer(Wear?TEXT("pack"):TEXT("wear"),Wear?TEXT("Pack the skates"):TEXT("Wear the skates"));
    V.Link(TEXT("paint"),TEXT("Change colours"));
    V.Link(TEXT("pins"),TEXT("See your badges"));
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    auto& H=C.Hero;
    if(!H.FindComponentByClass<UEBMInlineSkates>() || !EBMBook::Ready(H) || UEBMJourney::Find(H)!=&C.Session)
        return TEXT("Stand still on foot to visit the club.");
    EBMJourney::FChange T(H);
    auto Save=[&](const TCHAR* Note)->FString{return T.Commit()?FString(Note):T.Reason();};
    if(!T.Get(Club,TEXT("from")) && T.Items(Pair)==0)
    {
        const bool Make=Action==TEXT("make");
        if(Make && Table(C))
        {
            T.Use(TEXT("Metal"));
            T.Use(TEXT("Rubber"),2);
            T.Use(TEXT("Timber"));
            T.Train(EEBMSkill::Crafting,26);
            T.Emit(TEXT("Craft"),Pair);
        }
        else if(Action==TEXT("buy") && Shop(C))
        {
            T.Spend(Price);
            T.Emit(TEXT("Buy"),Pair);
        }
        else return TEXT("Try the bench or the open shop.");
        T.Set(Club,TEXT("from"),Make?1:2);
        T.Set(Club,TEXT("colour"),1);
        T.Give(Pair);
        return Save(TEXT("Your skates are packed. Choose Wear to try them."));
    }
    if(T.Items(Pair)!=1) return TEXT("Your skates need a matching receipt.");
    if(Topic==TEXT("paint") && Table(C))
        for(int32 I=0;I<3;++I)
            if(I!=Colour(C.Session) && Action==FString::Printf(TEXT("finish%d"),I))
            {
                T.Set(Club,TEXT("colour"),I+1);
                return Save(TEXT("Fresh colours on both boots."));
            }
    if(Action==TEXT("wear") && !T.Get(Club,TEXT("wear")))
    {
        T.Claim(Club,TEXT("wear"));
        return Save(TEXT("Skates on. Start gently on a clear path."));
    }
    if(Action==TEXT("pack") && T.Get(Club,TEXT("wear")))
    {
        T.Set(Club,TEXT("wear"),0);
        return Save(TEXT("Skates packed. Walk as usual."));
    }
    return TEXT("Choose again at the club.");
}
static EBMJourney::FRegistration SkateRule({Club,1,&Valid,&Describe,nullptr,&NeedsPair});
static EBMBook::FRegister SkateSection({Club,TEXT("Wheel Club   /   Inline skates"),137,&Show,&Use});
}
#endif
