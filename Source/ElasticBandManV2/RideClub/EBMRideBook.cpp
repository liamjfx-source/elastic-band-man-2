#include "EBMStreetRide.h"

namespace EBMStreetRide
{
using EBMBook::FContext;
using EBMBook::FView;
using EBMBook::EStation;

static int32 Model(const FString& Topic)
{
    for(int32 I=0;I<Count;++I)if(Topic==Kits[I].ID)return I;
    return INDEX_NONE;
}
static const TCHAR* Describe(const FString& Name)
{
    for(const auto& K:Kits)if(Name==K.Name)return K.Coach;
    return nullptr;
}
static bool ReceiptNeeded(const EBMJourney::FInventory& Bag)
{
    for(const auto& K:Kits)if(Bag.Contains(K.Name))return true;
    return false;
}
static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory& Bag)
{
    int32 Known=0;
    for(int32 I=0;I<Count;++I)
    {
        const int64 From=P.Read(Receipt(I));
        const int64 Turns=P.Read(Gates(I));
        const int32 N=Bag.FindRef(Kits[I].Name);
        if(N<0 || N>1 || From<0 || From>2 || (From>0)!=(N>0) ||
           Turns<0 || Turns>Finals || (!N && Turns)) return false;
        Known+=N+int32(Turns>0);
    }
    return Known>0 && Known==P.Values.Num();
}

bool Award(AEBMCharacter& H,int32 I)
{
    if(!Index(I) || UEBMRideClub::Chosen(H)!=I)return false;
    EBMJourney::FChange T(H);
    if(!T.Ready() || T.Items(Kits[I].Name)!=1 || !T.Get(Page,Receipt(I)))return false;
    const int64 Pairs=T.Get(Page,Gates(I))+1;
    if(Pairs<=0 || Pairs>Finals)return false;
    const int32 Prize=Pairs==1?1:Pairs==5?3:Pairs==Finals?5:0;
    T.Set(Page,Gates(I),Pairs);
    if(Prize)
    {
        T.Pay(Prize);
        T.Emit(TEXT("Slalom"),Kits[I].Name,1);
    }
    if(!T.Commit())return false;
    if(Prize)H.Notify(FString::Printf(TEXT("%s   %s medal   +\u00a3%d"),Kits[I].Name,
        Pairs==1?TEXT("Bronze"):Pairs==5?TEXT("Silver"):TEXT("Gold"),Prize));
    else H.Notify(FString::Printf(TEXT("%s   %d of %d turn pairs"),Kits[I].Name,int32(Pairs),Finals));
    return true;
}

static bool Shop(const FContext& C)
{
    return C.At(EStation::Shop) && EBMWorkshop::Open(C.Hero.GetWorld());
}
static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const int32 Which=Model(Topic);
    V.Tag=TEXT("Ride Club");
    V.Heading=TEXT("Choose your wheels");
    const int32 Riding=UEBMRideClub::Chosen(C.Hero);
    if(!Index(Which))
    {
        V.Text=TEXT("Make a ride at the workbench or buy one in the shop. Take it to a clear path.");
        V.Detail=Index(Riding)?FString::Printf(TEXT("Riding   /   %s"),Kits[Riding].Name):TEXT("Your rides stay in your pack when you load.");
        V.Hint=TEXT("To earn a medal, steer one way and then the other without stopping.");
        for(int32 I=0;I<Count;++I)
        {
            const auto& K=Kits[I];
            const auto Name=Owns(C.Hero,C.Session,I)?
                FString::Printf(TEXT("%s   /   %d pairs"),K.Name,int32(C.Session.Get(Page,Gates(I)))):
                FString::Printf(TEXT("%s   /   \u00a3%d"),K.Name,K.Price);
            V.Link(K.ID,Name);
        }
        return;
    }
    const auto& K=Kits[Which];
    V.Heading=K.Name;
    V.Text=K.Coach;
    if(!Owns(C.Hero,C.Session,Which))
    {
        V.Detail=FString::Printf(TEXT("Timber %d/%d    Metal %d/%d    Rubber %d/%d"),
            C.Hero.Inventory.FindRef(TEXT("Timber")),K.Wood,C.Hero.Inventory.FindRef(TEXT("Metal")),K.Metal,
            C.Hero.Inventory.FindRef(TEXT("Rubber")),K.Rubber);
        V.Hint=Shop(C)?FString(TEXT("Buy here, or make it at the workbench.")):C.Route(EStation::Bench);
        if(C.At(EStation::Bench))
            V.Offer(TEXT("build"),TEXT("Make it with these materials"),true);
        else if(!Shop(C))
            V.Hint=C.Route(EStation::Bench)+TEXT("   /   ")+C.Route(EStation::Shop);
        if(Shop(C))
            V.Offer(TEXT("pay"),FString::Printf(TEXT("Buy for \u00a3%d"),K.Price),true);
        else if(C.At(EStation::Shop))V.Hint=TEXT("This shop is closed. Try the workbench.");
        return;
    }
    const int32 N=int32(C.Session.Get(Page,Gates(Which)));
    V.Detail=FString::Printf(TEXT("%d / %d pairs    Bronze 1    Silver 5    Gold 12"),N,Finals);
    V.Hint=TEXT("Make a wide S on an open path. Keep moving through both turns.");
    if(Riding==Which)V.Offer(TEXT("walk"),TEXT("Pack it and walk"));
    else if(UEBMRideClub::Other(C.Hero))V.Hint=TEXT("Pack your skates or pogo stick first.");
    else V.Offer(TEXT("take"),Index(Riding)?TEXT("Switch to this ride"):TEXT("Ride it"));
}
static FString Use(const FContext& C,const FString& Topic,const FString& Pick)
{
    const int32 I=Model(Topic);
    auto& H=C.Hero;
    if(!Index(I) || !UEBMRideClub::Available(H) || UEBMJourney::Find(H)!=&C.Session ||
       !EBMBook::Ready(H))return TEXT("Stand still on foot to open Ride Club.");
    const auto& K=Kits[I];
    if(Owns(H,C.Session,I))
    {
        const int32 Prev=UEBMRideClub::Chosen(H);
        if(Pick==TEXT("take") && Prev!=I && UEBMRideClub::Select(H,I))
            return TEXT("Find an open path. Move to ride and let go to slow down.");
        if(Pick==TEXT("walk") && Prev==I && UEBMRideClub::Select(H,INDEX_NONE))
            return TEXT("Your ride is safely packed.");
        return TEXT("Check your ride first.");
    }
    EBMJourney::FChange T(H);
    if(!T.Ready() || T.Items(K.Name) || T.Get(Page,Receipt(I)))return TEXT("Check your pack first.");
    if(Pick==TEXT("build") && C.At(EStation::Bench))
    {
        T.Use(TEXT("Timber"),K.Wood);
        T.Use(TEXT("Metal"),K.Metal);
        T.Use(TEXT("Rubber"),K.Rubber);
        T.Train(EEBMSkill::Crafting,13+5*I);
        T.Set(Page,Receipt(I),1);
        T.Emit(TEXT("Craft"),K.Name);
    }
    else if(Pick==TEXT("pay") && Shop(C))
    {
        T.Spend(K.Price);
        T.Set(Page,Receipt(I),2);
    }
    else return TEXT("Visit the workbench or open shop first.");
    T.Give(K.Name);
    return T.Commit()?FString(TEXT("It's yours! Choose Ride to get moving.")):T.Reason();
}
static EBMJourney::FRegistration RideRule({Page,1,&Valid,&Describe,nullptr,&ReceiptNeeded});
static EBMBook::FRegister RideChapter({Page,TEXT("Ride Club   /   Bikes and boards"),139,&Show,&Use});
}
