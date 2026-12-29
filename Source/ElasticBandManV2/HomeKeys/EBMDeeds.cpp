#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../Workshop/EBMWorkshop.h")
#include "EBMListings.h"
#include "Engine/World.h"

namespace EBMHomes::Deeds
{
static bool Check(const FEBMProgressPage& P,const FInventory&)
{
    int32 Fields=0;
    auto Read=[&](const FString& K)
    {
        const int64 V=P.Read(K);
        if(V) ++Fields;
        return V;
    };
    auto Room=[&](const FString& Id)
    {
        const int64 Seat=Read(Key(Id,TEXT("seat")));
        const int64 Bench=Read(Key(Id,TEXT("bench")));
        const int64 Light=Read(Key(Id,TEXT("light")));
        const int64 Clock=Read(Key(Id,TEXT("clock")));
        const int64 Prize=Read(Key(Id,TEXT("prize")));
        return Seat<=1 && Bench<=1 && Light<=2 && Clock<=1 && Prize<=1 &&
               (!(Clock || Light || Prize) || Bench==1);
    };
    if(!Room(Camp)) return false;
    for(const auto& S:Sites)
    {
        const int64 K=Read(Key(S.Id,TEXT("key")));
        if(K>1 || (K && !Room(S.Id))) return false;
    }
    for(const auto& B:Work)
    {
        const int64 K=Read(Key(B.Id,TEXT("owner")));
        const int64 Due=Read(Key(B.Id,TEXT("due")));
        if(K>1 || (Due && !K) || Due>MAX_int32 || Due%B.Rate) return false;
    }
    return Fields==P.Values.Num();
}

FString Name(const FString& Id)
{
    const auto* S=Listing(Id);
    return S?FString(S->Name):FString(TEXT("Woodland tent"));
}

void ShowHomes(const FContext& C,const FString& Topic,FView& V)
{
    const auto& R=C.Session;
    auto* World=C.Hero.GetWorld();
    V.Tag=TEXT("ESTATE OFFICE   /   KEYS");
    const auto* S=Listing(Topic);
    if(!S)
    {
        V.Heading=TEXT("Homes");
        V.Text=TEXT("Your tent is always yours. Visit a front door to buy a home. Keep all the keys you earn.");
        V.Hint=FString::Printf(TEXT("Available to spend   \u00a3%d"),C.Hero.Money);
        for(const auto& H:Sites)
        {
            if(Owned(R,H.Id)) V.Link(H.Id,FString(H.Name)+TEXT("   /   Yours"));
            else if(Address(World,H.Id))
                V.Link(H.Id,FString::Printf(TEXT("%s   /   %s   \u00a3%d"),H.Type,H.Name,H.Price));
        }
        if(V.Choices.IsEmpty()) V.Detail=TEXT("No homes are listed here. Choose Furniture to improve your tent.");
        return;
    }
    auto* House=Address(World,S->Id);
    V.Heading=S->Name;
    V.Text=FString(S->Type)+TEXT("\n")+S->Features;
    if(!House){V.Hint=TEXT("This address is not loaded. Your key stays safe.");return;}
    auto* Door=House->Door.Get();
    const bool Close=Beside(C.Hero,*Door,320.);
    const FVector To=Door->GetActorLocation()-C.Hero.GetActorLocation();
    const double Yaw=FMath::UnwindDegrees(To.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    V.Detail=Close?TEXT("You are at the door."):
        FString::Printf(TEXT("Door   %.0f m %s"),To.Size2D()*.01,FMath::Abs(Yaw)<30.?TEXT("ahead"):
        FMath::Abs(Yaw)>145.?TEXT("behind"):Yaw<0.?TEXT("to your left"):TEXT("to your right"));
    if(Owned(R,Topic)){V.Hint=TEXT("You own this home. Use its door and open Furniture inside.");return;}
    V.Hint=FString::Printf(TEXT("Price \u00a3%d    In your pocket \u00a3%d    No resale"),S->Price,C.Hero.Money);
    if(Close && C.Hero.Money>=S->Price) V.Offer(TEXT("buy"),FString::Printf(TEXT("Buy %s for \u00a3%d"),S->Name,S->Price),true);
}

FString BuyHome(const FContext& C,const FString& Topic,const FString& Action)
{
    const auto* S=Listing(Topic);
    auto* House=Address(C.Hero.GetWorld(),Topic);
    if(Action!=TEXT("buy") || !S || !House || Owned(C.Session,Topic) || !Beside(C.Hero,*House->Door,320.))
        return TEXT("Visit the front door and check the listing again.");
    FChange T(C.Hero);
    T.Spend(S->Price);
    T.Claim(Page,Key(Topic,TEXT("key")));
    T.Emit(TEXT("Home"),Topic);
    return T.Commit()?FString(TEXT("The key is yours. Use the door to go in.")):T.Reason();
}

const FCompany* Business(const FString& Id)
{
    for(const auto& B:Work) if(Id==B.Id) return &B;
    return nullptr;
}
void ShowWork(const FContext& C,const FString& Topic,FView& V)
{
    const auto Time=EBMLocalTime::Read(C.Hero.GetWorld());
    if(!C.Hero.FindComponentByClass<UEBMHomeKeys>())
    {
        V.Heading=TEXT("Local businesses");
        V.Text=TEXT("These businesses are unavailable here. Your saved earnings stay safe.");
        return;
    }
    V.Tag=TEXT("LOCAL BUSINESSES   /   ")+Time.Face();
    const auto* B=Business(Topic);
    if(!B)
    {
        V.Heading=TEXT("Work for yourself");
        V.Text=TEXT("Earn while you play. Each full minute of open time adds profit. Visit the business to collect it.");
        V.Hint=TEXT("No stock to manage. Earnings pause in menus and while you are away.");
        for(const auto& Job:Work)
        {
            const bool Own=C.Session.Get(Page,Key(Job.Id,TEXT("owner")))!=0;
            V.Link(Job.Id,FString::Printf(TEXT("%s   /   %s \u00a3%d"),Job.Name,Own?TEXT("Collect"):TEXT("Buy"),
                Own?int32(C.Session.Get(Page,Key(Job.Id,TEXT("due")))):Job.Price));
        }
        return;
    }
    const bool Own=C.Session.Get(Page,Key(Topic,TEXT("owner")))!=0;
    const int32 Owed=int32(C.Session.Get(Page,Key(Topic,TEXT("due"))));
    V.Heading=B->Name;
    V.Text=FString::Printf(TEXT("\u00a3%d each full minute. Open %02d:00 to %02d:00."),B->Rate,B->Start/60,B->End/60);
    V.Hint=C.Route(B->Station);
    V.Detail=Own?FString::Printf(TEXT("Ready to collect   \u00a3%d"),Owed):
        FString::Printf(TEXT("Price \u00a3%d    You have \u00a3%d    No resale"),B->Price,C.Hero.Money);
    if(!Time.Open(B->Start,B->End)){V.Hint=Time.bAvailable?TEXT("Closed. Come back during opening hours."):TEXT("Opening hours unavailable.");return;}
    if(!C.At(B->Station)) return;
    if(Own && Owed) V.Offer(TEXT("collect"),FString::Printf(TEXT("Collect \u00a3%d"),Owed));
    else if(!Own && C.Hero.Money>=B->Price)
        V.Offer(TEXT("buy"),FString::Printf(TEXT("Buy %s for \u00a3%d"),B->Name,B->Price),true);
}
FString Trade(const FContext& C,const FString& Topic,const FString& Action)
{
    const auto* B=Business(Topic);
    if(!B || !C.Hero.FindComponentByClass<UEBMHomeKeys>() || !C.At(B->Station) || !EBMLocalTime::Read(C.Hero.GetWorld()).Open(B->Start,B->End))
        return TEXT("Visit during business hours.");
    FChange T(C.Hero);
    const auto Own=Key(Topic,TEXT("owner")),Due=Key(Topic,TEXT("due"));
    if(Action==TEXT("buy") && !T.Get(Page,Own))
    {
        T.Spend(B->Price);
        T.Claim(Page,Own);
        T.Emit(TEXT("Business"),Topic);
        return T.Commit()?FString(TEXT("You're the owner! Visit again to collect your earnings.")):T.Reason();
    }
    if(Action!=TEXT("collect") || !T.Get(Page,Own) || !T.Get(Page,Due)) return TEXT("No profit to collect yet.");
    const int32 Profit=int32(T.Get(Page,Due));
    T.Pay(Profit);
    T.Set(Page,Due,0);
    T.Emit(TEXT("Profit"),Topic,Profit);
    return T.Commit()?FString::Printf(TEXT("You collected \u00a3%d."),Profit):T.Reason();
}

void Decorate(const FContext& C,const FString&,FView& V)
{
    auto* Homes=C.Hero.FindComponentByClass<UEBMHomeKeys>();
    const FString Id=Homes?Homes->Here():FString();
    V.Tag=TEXT("AT HOME   /   FURNITURE");
    if(Id.IsEmpty())
    {
        V.Heading=TEXT("Make yourself at home");
        V.Text=TEXT("Stand beside the tent or inside a home you own, near its clear work area. Give the furniture a little room.");
        V.Hint=C.Route(EStation::Tent);
        return;
    }
    V.Heading=Name(Id);
    V.Text=TEXT("Use Workshop recipes at your own bench. Pack a stool or clock to take it with you.");
    auto Read=[&](const TCHAR* K){return C.Session.Get(Page,Key(Id,K));};
    V.Detail=FString::Printf(TEXT("Timber %d     Metal %d     Glass %d"),C.Hero.Inventory.FindRef(TEXT("Timber")),
        C.Hero.Inventory.FindRef(TEXT("Metal")),C.Hero.Inventory.FindRef(TEXT("Glass")));
    V.Offer(Id+TEXT(".seat"),Read(TEXT("seat"))?TEXT("Pack the stool"):TEXT("Place a folding stool"));
    if(!Read(TEXT("bench")))
    {
        V.Offer(Id+TEXT(".bench"),TEXT("Build bench   /   3 timber and 2 metal"),true);
        return;
    }
    V.Offer(Id+TEXT(".clock"),Read(TEXT("clock"))?TEXT("Pack the clock"):TEXT("Place a wall clock"));
    const int64 Light=Read(TEXT("light"));
    V.Offer(Id+TEXT(".light"),Light==2?TEXT("Turn off the lamp"):Light==1?TEXT("Turn on the lamp"):
        TEXT("Make lamp   /   1 glass and 1 metal"),!Light);
    if(Receipted(C.Session)) V.Offer(Id+TEXT(".prize"),Read(TEXT("prize"))?TEXT("Put the trophy away"):TEXT("Show your boss trophy"));
    else V.Hint=TEXT("Secure a boss keepsake to display a trophy here.");
}

FString Furnish(const FContext& C,const FString&,const FString& Action)
{
    auto* Homes=C.Hero.FindComponentByClass<UEBMHomeKeys>();
    const FString Id=Homes?Homes->Here():FString();
    if(!Ready(C.Hero) || Id.IsEmpty() || !Owned(C.Session,Id)) return TEXT("Move closer to your home.");
    FChange T(C.Hero);
    const bool Held=T.Get(Page,Action)>0;
    const bool Bench=T.Get(Page,Key(Id,TEXT("bench")))>0;
    if(Action==Key(Id,TEXT("seat")) || (Bench && Action==Key(Id,TEXT("clock"))))
    {
        const TCHAR* Item=Action==Key(Id,TEXT("seat"))?TEXT("Folding stool"):TEXT("Wall clock");
        if(Held) T.Give(Item); else T.Use(Item);
        T.Set(Page,Action,Held?0:1);
    }
    else if(Action==Key(Id,TEXT("bench")) && !Bench)
    {
        T.Use(TEXT("Timber"),3);
        T.Use(TEXT("Metal"),2);
        T.Claim(Page,Action);
        T.Train(EEBMSkill::Construction,35);
    }
    else if(Bench && Action==Key(Id,TEXT("light")))
    {
        if(!Held)
        {
            T.Use(TEXT("Glass"));
            T.Use(TEXT("Metal"));
            T.Train(EEBMSkill::Construction,16);
        }
        T.Set(Page,Action,T.Get(Page,Action)==2?1:2);
    }
    else if(Bench && Action==Key(Id,TEXT("prize")) && Receipted(C.Session))
        T.Set(Page,Action,Held?0:1);
    else return TEXT("Look at the room again.");
    T.Emit(TEXT("Furnish"),Action);
    return T.Commit()?FString(TEXT("Room updated. Resume to see it.")):T.Reason();
}
static FRegistration Rule({Page,1,&Check,nullptr,nullptr});
static FRegister Homes({TEXT("homes"),TEXT("Homes and keys"),90,&ShowHomes,&BuyHome});
static FRegister Company({TEXT("work"),TEXT("Run a business"),91,&ShowWork,&Trade});
static FRegister Furniture({TEXT("furniture"),TEXT("Furniture"),92,&Decorate,&Furnish});
}
#endif

