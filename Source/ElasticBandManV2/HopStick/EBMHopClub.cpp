#include "EBMHopRide.h"

namespace EBMHop
{
using EBMBook::EStation;
using EBMBook::FContext;
using EBMBook::FView;
constexpr int32 Price=18;
static bool NeedsReceipt(const EBMJourney::FInventory& Pack){return Pack.Contains(Item);}
static const TCHAR* Description(const FString& Name)
{
    return Name==Item?TEXT("Pogo stick. Choose Hop Club in Out and about to ride or pack it."):nullptr;
}
static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory& Pack)
{
    const int64 From=P.Read(TEXT("from")),N=P.Read(TEXT("landings"));
    return Pack.FindRef(Item)==1 && (From==1 || From==2) && N>=0 && N<=Finish &&
        P.Values.Num()==1+int32(N>0);
}

bool Land(AEBMCharacter& H)
{
    auto* Game=UEBMJourney::Find(H);
    if(!Game || !UEBMHopStick::Chosen(H) || !Game->Writable()) return false;
    EBMJourney::FChange T(H);
    if(!T.Ready() || T.Items(Item)!=1 || !T.Get(Page,TEXT("from"))) return false;
    const int64 Total=T.Get(Page,TEXT("landings"))+1;
    if(Total<1 || Total>Finish) return false;
    T.Set(Page,TEXT("landings"),Total);
    const int32 Pay=Total==3?2:Total==15?4:Total==Finish?7:0;
    if(Pay)
    {
        T.Pay(Pay);
        T.Emit(TEXT("Pogo"),TEXT("Landing ribbon"),1);
    }
    if(!T.Commit()) return false;
    if(Pay) H.Notify(FString::Printf(TEXT("New ribbon! %d landings   +\u00a3%d"),int32(Total),Pay));
    return true;
}
static bool Shop(const FContext& C)
{
    return C.At(EStation::Shop) && EBMWorkshop::Open(C.Hero.GetWorld());
}
static void Show(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("HOP CLUB   /   WOODLAND");
    V.Heading=TEXT("My pogo stick");
    if(!Owns(C.Hero,C.Session))
    {
        const bool Bench=Topic==TEXT("bench") || (Topic.IsEmpty() && C.At(EStation::Bench));
        V.Text=TEXT("Make a pogo stick from metal, rubber and timber. Or buy one at the shop. It lasts forever.");
        V.Detail=FString::Printf(TEXT("Metal %d/1    Rubber %d/1    Timber %d/1"),
            C.Hero.Inventory.FindRef(TEXT("Metal")),C.Hero.Inventory.FindRef(TEXT("Rubber")),C.Hero.Inventory.FindRef(TEXT("Timber")));
        V.Hint=C.Route(Bench?EStation::Bench:EStation::Shop);
        if(!Bench && C.At(EStation::Shop) && !Shop(C)) V.Hint=TEXT("The shop is closed. You can still use the workbench.");
        if(C.At(EStation::Bench)) V.Offer(TEXT("build"),TEXT("Use one of each at the workbench"),true);
        else V.Link(TEXT("bench"),TEXT("Find the workbench"));
        if(Shop(C)) V.Offer(TEXT("buy"),FString::Printf(TEXT("Buy a pogo stick for \u00a3%d"),Price),true);
        else V.Link(TEXT("shop"),FString::Printf(TEXT("Find the shop   /   \u00a3%d"),Price));
        return;
    }
    const bool Riding=UEBMHopStick::Chosen(C.Hero);
    const bool Wheels=C.Session.Get(TEXT("skateclub"),TEXT("wear"))!=0;
    const int32 N=int32(C.Session.Get(Page,TEXT("landings")));
    V.Text=TEXT("Keep moving on a clear, level path to bounce. Run for a higher hop. Stop moving to settle.");
    V.Hint=Riding?TEXT("Choose Pack to walk again. A blocked hop turns into a normal step."):
        Wheels?TEXT("Pack your skates in Wheel Club first."):TEXT("Choose Ride for this visit. Your stick starts packed after loading.");
    V.Detail=N==Finish?TEXT("Three ribbons! Keep bouncing for fun."):
        FString::Printf(TEXT("%d / 3 ribbons   |   %d more landings for the next one"),Ribbons(N),(N<3?3:N<15?15:Finish)-N);
    if(Riding) V.Offer(TEXT("pack"),TEXT("Pack my stick"));
    else if(!Wheels) V.Offer(TEXT("ride"),TEXT("Ride my pogo stick"));
    if(Topic==TEXT("pins"))
    {
        V.Heading=TEXT("Landing ribbons");
        V.Text=TEXT("3 landings   \u00a32      15 landings   \u00a34      60 landings   \u00a37");
        V.Hint=TEXT("Hop forward and land on a steady path. The ribbons stay on your handlebars.");
    }
    else V.Link(TEXT("pins"),TEXT("See the prizes"));
}
static FString Use(const FContext& C,const FString&,const FString& Choice)
{
    auto& H=C.Hero;
    if(!UEBMHopStick::Available(H) || UEBMJourney::Find(H)!=&C.Session || !EBMBook::Ready(H))
        return TEXT("Stand still on foot to visit Hop Club.");
    if(Owns(H,C.Session))
    {
        if(Choice==TEXT("ride") && !UEBMHopStick::Chosen(H) && UEBMHopStick::Select(H,true))
            return TEXT("Move along a level path to start hopping.");
        if(Choice==TEXT("pack") && UEBMHopStick::Chosen(H) && UEBMHopStick::Select(H,false))
            return TEXT("Packed. You can walk again.");
        return TEXT("Check your equipment and try again.");
    }
    EBMJourney::FChange T(H);
    if(T.Items(Item) || T.Get(Page,TEXT("from"))) return TEXT("Keep your original receipt.");
    if(Choice==TEXT("build") && C.At(EStation::Bench))
    {
        T.Use(TEXT("Metal"));
        T.Use(TEXT("Rubber"));
        T.Use(TEXT("Timber"));
        T.Train(EEBMSkill::Crafting,19);
        T.Emit(TEXT("Craft"),Item);
        T.Set(Page,TEXT("from"),1);
    }
    else if(Choice==TEXT("buy") && Shop(C))
    {
        T.Spend(Price);
        T.Set(Page,TEXT("from"),2);
    }
    else return TEXT("Visit the shop or workbench first.");
    T.Give(Item);
    return T.Commit()?FString(TEXT("Your pogo stick is packed. Choose Ride to try it.")):T.Reason();
}
static EBMJourney::FRegistration HopRule({Page,1,&Valid,&Description,nullptr,&NeedsReceipt});
static EBMBook::FRegister HopChapter({Page,TEXT("Hop Club   /   Pogo stick"),138,&Show,&Use});
}

