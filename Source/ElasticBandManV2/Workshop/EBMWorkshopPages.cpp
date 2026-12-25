#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMWorkshop.h"
#include "EBMOpeningHours.h"

namespace EBMWorkshop::Pages
{
using namespace EBMBook;

FString Status(const FContext& C)
{
    const auto Clock=EBMLocalTime::Read(C.Hero.GetWorld());
    return FString::Printf(TEXT("%s     %s     You have \u00a3%d."),*Clock.Face(),
        !Clock.bAvailable?TEXT("Check the clock"):Clock.Open(420,1260)?TEXT("Open until 21:00"):TEXT("Opens at 07:00"),
        C.Hero.Money);
}

void Bench(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("WOODLAND   /   WORKSHOP");
    if(Topic.IsEmpty())
    {
        V.Heading=TEXT("What would you like to make?");
        V.Text=TEXT("Use the sawmill for timber. Choose a recipe here and take the parts to the workbench.");
        V.Hint=C.Route(EStation::Bench);
        V.Detail=TEXT("To make your first axe, use the workbench as usual with 2 timber and 3 scrap metal.");
        if(C.Hero.Inventory.FindRef(Lamp)>0)
            V.Offer(TEXT("light"),C.Session.Get(Page,TEXT("light"))?TEXT("Turn lantern off"):TEXT("Turn lantern on"));
        V.Link(TEXT("help"),TEXT("Where to find parts"));
        for(const auto& Plan:Recipes())
            V.Link(Plan.Id,FString::Printf(TEXT("%s     x%d"),Plan.Output,Plan.Amount));
        return;
    }
    if(Topic==TEXT("help"))
    {
        V.Heading=TEXT("Every part has a use");
        V.Text=TEXT("Collect scrap for rubber, plastic and the occasional working circuit. Look through stones for glass. A magnet and sieve help as soon as you have them.");
        V.Hint=TEXT("Sort scrap into metal at the bench. Buy cloth and spare parts at the shop.");
        V.Detail=C.Route(EStation::Shop);
        return;
    }
    const auto* Plan=Recipe(Topic);
    const auto* G=Product(Topic);
    if(!Plan || !G){V.Heading=TEXT("Choose a recipe");return;}
    V.Heading=FString::Printf(TEXT("%s     x%d"),Plan->Output,Plan->Amount);
    V.Text=G->Help?G->Help:TEXT("Use a healing bundle from your backpack when you lose bands.");
    V.Hint=C.Route(EStation::Bench);
    V.Detail=FString::Printf(TEXT("%s\nIn your bag / needed for one batch\n%s"),*NameOf(Plan->Skill),*Cost(*Plan,C.Hero));
    if(C.At(EStation::Bench))
    {
        V.Offer(TEXT("make"),FString::Printf(TEXT("Make %d %s"),Plan->Amount,Plan->Output),true);
        bool HasFive=true;
        for(const auto& Part:Plan->Inputs)
            if(Part.Name && C.Hero.Inventory.FindRef(Part.Name)<5*Part.Units) HasFive=false;
        if(HasFive) V.Offer(TEXT("five"),FString::Printf(TEXT("Use five batches for %d %s"),5*Plan->Amount,Plan->Output),true);
    }
}

FString Build(const FContext& C,const FString& Topic,const FString& Id)
{
    if(Topic.IsEmpty() && Id==TEXT("light")) return ToggleLight(C.Hero);
    const auto* Plan=Recipe(Topic);
    if(!Plan || (Id!=TEXT("make") && Id!=TEXT("five"))) return TEXT("Choose a recipe.");
    return Make(C.Hero,*Plan,Id==TEXT("five")?5:1);
}

struct FLot {const TCHAR* Key;int32 Count;bool Buy;};
constexpr FLot Lots[]={
    {TEXT("b1"),1,true},{TEXT("b5"),5,true},{TEXT("s1"),1,false},
    {TEXT("s5"),5,false},{TEXT("s10"),10,false}
};

void Market(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("WOODLAND   /   TRADING COUNTER");
    V.Detail=Status(C);
    V.Hint=C.Route(EStation::Shop);
    if(Topic.IsEmpty())
    {
        V.Heading=TEXT("Buy and sell");
        V.Text=TEXT("Choose an item to see the price. Use the usual shop action to secure adventure loot at any time.");
        for(const auto& G:Stock())
        {
            const int32 N=C.Hero.Inventory.FindRef(G.Name);
            if(G.Buy>0 || N>0)
                V.Link(G.Id,FString::Printf(TEXT("%s     %d in bag"),G.Name,N));
        }
        return;
    }
    const auto* G=Product(Topic);
    if(!G){V.Heading=TEXT("Choose another item");return;}
    const int32 N=C.Hero.Inventory.FindRef(G->Name);
    V.Heading=FString::Printf(TEXT("%s     x%d"),G->Name,N);
    V.Text=G->Buy>0?FString::Printf(TEXT("Buy for \u00a3%d each or sell for \u00a3%d each."),G->Buy,G->Sell):
        FString::Printf(TEXT("Sell for \u00a3%d each."),G->Sell);
    if(G->Help) V.Text+=FString(TEXT(" "))+G->Help;
    if(!C.At(EStation::Shop) || !Open(C.Hero.GetWorld())) return;
    for(const auto& Lot:Lots)
    {
        const int32 Each=Lot.Buy?G->Buy:G->Sell;
        if(Each<=0 || (!Lot.Buy && N<Lot.Count)) continue;
        V.Offer(Lot.Key,FString::Printf(TEXT("%s %d %s for \u00a3%d"),Lot.Buy?TEXT("Buy"):TEXT("Sell"),
                  Lot.Count,G->Name,Each*Lot.Count),true);
    }
}

FString Exchange(const FContext& C,const FString& Topic,const FString& Id)
{
    if(const auto* G=Product(Topic))
        for(const auto& Lot:Lots) if(Id==Lot.Key) return Trade(C.Hero,*G,Lot.Count,Lot.Buy);
    return TEXT("Choose a new trade.");
}

void Jobs(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("WOODLAND   /   NOTICE BOARD");
    auto Paid=[&](const FOrder& J){return C.Session.Get(Page,FString(TEXT("job."))+J.Id)>0;};
    if(Topic.IsEmpty())
    {
        V.Heading=TEXT("Lend a hand");
        V.Text=TEXT("Pick any job. You can check the order here before taking your work to the customer.");
        int32 Count=0;
        for(const auto& J:Orders())
        {
            const bool Done=Paid(J);
            Count+=Done;
            V.Link(J.Id,Done?FString::Printf(TEXT("%s     Delivered"),J.Client):
                   FString::Printf(TEXT("%s     \u00a3%d"),J.Client,J.Pay));
        }
        V.Detail=FString::Printf(TEXT("%d of %d orders delivered"),Count,Orders().Num());
        return;
    }
    const auto* J=Order(Topic);
    if(!J){V.Heading=TEXT("Choose an order");return;}
    V.Heading=J->Client;
    if(Paid(*J))
    {
        V.Text=FString::Printf(TEXT("You delivered %d %s and earned \u00a3%d."),J->Need.Units,J->Need.Name,J->Pay);
        V.Hint=TEXT("You can make more to sell at the trading counter.");
        return;
    }
    V.Text=J->Line;
    const int32 N=C.Hero.Inventory.FindRef(J->Need.Name);
    V.Detail=FString::Printf(TEXT("%s     %d / %d     Fee \u00a3%d"),J->Need.Name,N,J->Need.Units,J->Pay);
    if(N<J->Need.Units){V.Hint=TEXT("Choose Workshop for the recipe. ")+C.Route(EStation::Bench);return;}
    V.Hint=C.Route(J->Place);
    if(J->Place==EStation::Shop && !Open(C.Hero.GetWorld())) {V.Hint=Status(C);return;}
    if(C.At(J->Place)) V.Offer(TEXT("give"),FString::Printf(TEXT("Hand over %d %s for \u00a3%d"),
                            J->Need.Units,J->Need.Name,J->Pay),true);
}
FString Finish(const FContext& C,const FString& Topic,const FString& Id)
{
    const auto* J=Order(Topic);
    if(!J || Id!=TEXT("give")) return TEXT("Check the order.");
    return Deliver(C.Hero,*J);
}

static FRegister Tools({TEXT("bench"),TEXT("Workshop and lantern"),30,&Bench,&Build});
static FRegister Shop({TEXT("counter"),TEXT("Buy and sell"),40,&Market,&Exchange});
static FRegister OrdersBoard({TEXT("orders"),TEXT("Paid orders"),50,&Jobs,&Finish});
}
#endif
