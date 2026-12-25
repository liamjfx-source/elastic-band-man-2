#include "EBMThreadStock.h"

namespace EBMThread
{
static const TCHAR* Description(const FString& Name)
{
    for(const auto& Piece:Goods)
        if(Name.Equals(Piece.Name,ESearchCase::CaseSensitive)) return Piece.Detail;
    return nullptr;
}
static bool Needs(const EBMJourney::FInventory& Bag)
{
    for(const auto& Piece:Goods) if(Bag.Contains(Piece.Name)) return true;
    return false;
}

static bool Accept(const FEBMProgressPage& P,const EBMJourney::FInventory& Bag)
{
    int32 Fields=0;
    for(const auto& Piece:Goods)
    {
        const int64 Owned=P.Read(Piece.Id);
        if(Owned>1 || Owned!=Bag.FindRef(Piece.Name)) return false;
        if(Owned) ++Fields;
    }
    for(int32 K=0;K<2;++K)
    {
        const int64 Worn=P.Read(Slot[K]);
        if(!Worn) continue;
        if(Worn<=K*PerSlot || Worn>(K+1)*PerSlot || !P.Read(Goods[Worn-1].Id)) return false;
        ++Fields;
    }
    return Needs(Bag) && P.Values.Num()==Fields;
}

static EBMJourney::FRegistration Keep({Page,1,Accept,Description,nullptr,Needs});

static int32 Garment(const FString& Topic)
{
    for(int32 I=0;I<Count;++I) if(Topic==Goods[I].Id) return I;
    return INDEX_NONE;
}

static void Wardrobe(const EBMBook::FContext& C,const FString& Topic,EBMBook::FView& V)
{
    using EBMBook::EStation;
    auto& H=C.Hero;
    V.Tag=TEXT("WARDROBE");
    V.Heading=TEXT("Headwear and bags");
    if(!UEBMThreadShop::Find(H))
    {
        V.Text=TEXT("The changing room is closed. Your clothes stay in your bag.");
        return;
    }
    const int32 I=Garment(Topic);
    if(I==INDEX_NONE)
    {
        const int32 Hat=Wearing(H,C.Session,0);
        const int32 Bag=Wearing(H,C.Session,1);
        V.Text=FString::Printf(TEXT("Wearing   /   %s   +   %s"),Hat>=0?Goods[Hat].Name:TEXT("No hat"),
                               Bag>=0?Goods[Bag].Name:TEXT("No belt"));
        V.Hint=TEXT("Try anything for free. Buy at the shop or make it at the workbench.");
        V.Detail=TEXT("Mix one hat and one bag. Your battle gear still works.");
        for(int32 J=0;J<Count;++J)
        {
            FString Label=Goods[J].Name;
            if(J==Hat || J==Bag) Label+=TEXT("   /   On");
            else if(C.Session.Get(Page,Goods[J].Id)) Label+=TEXT("   /   Yours");
            V.Link(Goods[J].Id,Label);
        }
        return;
    }
    const auto& E=Goods[I];
    const int32 Current=Wearing(H,C.Session,I/PerSlot);
    V.Heading=E.Name;
    V.Text=E.Detail;
    if(C.Session.Get(Page,E.Id))
    {
        V.Hint=TEXT("Keep this piece when you change. You can put it back on any time.");
        if(Current==I) V.Offer(TEXT("off"),TEXT("Take off"));
        else V.Offer(TEXT("wear"),TEXT("Put on"));
        return;
    }
    const bool Shop=C.At(EStation::Shop);
    const bool Bench=C.At(EStation::Bench);
    V.Hint=FString::Printf(TEXT("Fabric %d/%d   +   %s %d/1   or buy for GBP %d"),
        H.Inventory.FindRef(TEXT("Fabric")),E.Cloth,E.Trim,H.Inventory.FindRef(E.Trim),E.Cost);
    V.Detail=Shop?TEXT("Open from 07:00 to 21:00."):Bench?TEXT("Make it once and keep it."):
        C.Route(EStation::Shop);
    V.Offer(TEXT("try"),TEXT("Try for 12 seconds   /   Free"));
    if(Shop && EBMWorkshop::Open(H.GetWorld()))
        V.Offer(TEXT("buy"),FString::Printf(TEXT("Buy and wear   /   GBP %d"),E.Cost),true);
    if(Bench) V.Offer(TEXT("make"),FString::Printf(TEXT("Make with %d Fabric and 1 %s"),E.Cloth,E.Trim),true);
}

static FString Choose(const EBMBook::FContext& C,const FString& Topic,const FString& Action)
{
    auto& H=C.Hero;
    auto* Dress=UEBMThreadShop::Find(H);
    const int32 I=Garment(Topic);
    if(!Dress || I<0 || !EBMBook::Ready(H)) return TEXT("Stand still and choose a piece.");
    const auto& E=Goods[I];
    const int32 K=I/PerSlot;
    if(Action==TEXT("try"))
        return Dress->TryOn(H,I)?TEXT("Close the book to try it. Your own outfit comes back."):
            TEXT("Choose an unowned piece to try.");
    EBMJourney::FChange Tx(H);
    if(Action==TEXT("buy") || Action==TEXT("make"))
    {
        if(Tx.Get(Page,E.Id) || Tx.Items(E.Name)) return TEXT("You already have this piece.");
        if(Action==TEXT("buy"))
        {
            if(!C.At(EBMBook::EStation::Shop) || !EBMWorkshop::Open(H.GetWorld()))
                return TEXT("Visit the shop between 07:00 and 21:00.");
            if(!Tx.Spend(E.Cost)) return Tx.Reason();
        }
        else
        {
            if(!C.At(EBMBook::EStation::Bench)) return TEXT("Take your materials to the workbench.");
            if(!Tx.Use(TEXT("Fabric"),E.Cloth) || !Tx.Use(E.Trim) ||
               !Tx.Train(EEBMSkill::Crafting,12+4*E.Cloth)) return Tx.Reason();
        }
        if(!Tx.Claim(Page,E.Id) || !Tx.Give(E.Name) ||
           !Tx.Emit(Action==TEXT("buy")?TEXT("Buy"):TEXT("Craft"),E.Name)) return Tx.Reason();
    }
    else
    {
        const bool On=Action==TEXT("wear");
        if((!On && Action!=TEXT("off")) || Tx.Get(Page,E.Id)!=1 || Tx.Items(E.Name)!=1 ||
           On==(Wearing(H,C.Session,K)==I)) return TEXT("Check what you are wearing.");
    }
    const bool Off=Action==TEXT("off");
    if(!Tx.Set(Page,Slot[K],Off?0:I+1) || !Tx.Commit()) return Tx.Reason();
    Dress->CancelPreview();
    return Off?TEXT("Kept in your backpack."):FString(TEXT("Wearing "))+E.Name+TEXT(". Save to keep your choice.");
}

static EBMBook::FRegister Rack({Page,TEXT("Wardrobe"),39,Wardrobe,Choose});
}

