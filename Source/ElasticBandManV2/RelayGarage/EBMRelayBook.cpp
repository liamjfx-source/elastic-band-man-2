#include "EBMRelayGarage.h"
#if __has_include("../Meridian/EBMMeridianCity.h") && __has_include("../Storybook/EBMStorybook.h")
#include "EBMRelayBook.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMRelay
{
using EBMBook::FContext;
using EBMBook::FView;

bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMRelayGarage"));
    return On && EBMJourney::Enabled();
}

static const TCHAR* Describe(const FString& Item)
{
    for(const auto& Car:Models)
        if(Item==Car.Key) return TEXT("Your Meridian car. Choose a finish beside it. Your car charges faster at a bay.");
    return nullptr;
}
static bool Needs(const EBMJourney::FInventory& Bag)
{
    for(const auto& Car:Models) if(Bag.FindRef(Car.Key)) return true;
    return false;
}
static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory& Bag)
{
    int32 Known=0;
    for(const auto& Car:Models)
    {
        const int64 Title=P.Read(Car.Title),Coat=P.Read(Car.Coat);
        const int64 Wins=P.Read(Car.Count),Best=P.Read(Car.Best);
        if(Title>1 || Bag.FindRef(Car.Key)!=Title || Coat>=Colours || (Coat && !Title) ||
           Wins>MAX_int32 || Best>MAX_int32 || bool(Wins)!=bool(Best)) return false;
        Known+=int32(Title>0)+int32(Coat>0)+int32(Wins>0)+int32(Best>0);
    }
    return Known && P.Values.Num()==Known;
}

FString Award(AEBMCharacter& Hero,UEBMJourney& Run,bool Flight,double Seconds)
{
    if(!Enabled() || !Run.Writable() || UEBMJourney::Find(Hero)!=&Run ||
       !FMath::IsFinite(Seconds) || Seconds<=0. || Seconds>double(MAX_int32)/10.)
        return TEXT("Delivery complete. No payment. Open your adventure again.");
    const auto& M=Model(Flight);
    EBMJourney::FChange T(Hero);
    const int64 Time=FMath::Max<int64>(1,FMath::RoundToInt64(Seconds*10.));
    const int64 Best=T.Get(Page,M.Best);
    T.Increase(Page,M.Count,1);
    T.Set(Page,M.Best,Best?FMath::Min(Best,Time):Time);
    T.Pay(M.Pay);
    T.Emit(TEXT("Relay"),M.Title);
    if(!T.Commit()) return TEXT("Delivery complete. No payment. ")+T.Reason();
    return FString::Printf(TEXT("%s   +GBP %d   |   Run %lld   |   Best %.1f s"),M.Name,M.Pay,
        (long long)Run.Get(Page,M.Count),double(Run.Get(Page,M.Best))*.1);
}

static FString Where(const FContext& C,const UEBMRelayGarage& G)
{
    if(G.Beside(C.Hero)) return TEXT("You are beside this car. Use the normal boarding button to drive.");
    const FVector D=G.GetOwner()->GetActorLocation()-C.Hero.GetActorLocation();
    const double Angle=FMath::UnwindDegrees(D.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    const auto* Side=FMath::Abs(Angle)<27.?TEXT("ahead"):FMath::Abs(Angle)>151.?TEXT("behind you"):
                     Angle<0.?TEXT("left"):TEXT("right");
    if(FMath::Abs(D.Z)>480.) return FString::Printf(TEXT("%.0f m %s, %.0f m %s."),D.Size2D()*.01,Side,FMath::Abs(D.Z)*.01,
        D.Z>0.?TEXT("above"):TEXT("below"));
    if(D.Size2D()<=395.) return TEXT("Stand beside the door and finish your current action.");
    return FString::Printf(TEXT("Parked %.0f m %s as your hero stands."),D.Size2D()*.01,Side);
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("MERIDIAN   /   RELAY WORKS");
    if(Topic.IsEmpty())
    {
        V.Heading=TEXT("Two ways to deliver");
        V.Text=TEXT("Both cars are free to drive. Stop at Relay Works and start a round. Use the same transfer button at each stop.");
        V.Detail=TEXT("Go at your own pace. Finish in the same car to get paid. Getting out ends this round.");
        V.Hint=TEXT("Buy a car to keep its key, change the paint and charge faster.");
        for(const auto& M:Models)
        {
            auto* G=UEBMRelayGarage::Find(C.Hero,M.Flight);
            if(G || C.Session.Get(Page,M.Title) || C.Session.Get(Page,M.Count))
                V.Link(M.Title,FString::Printf(TEXT("%s   /   \u00a3%d per round%s"),M.Name,M.Pay,
                    C.Session.Get(Page,M.Title)?TEXT("   /   Yours"):TEXT("")));
        }
        return;
    }
    for(const auto& M:Models)
    {
        if(Topic!=M.Title) continue;
        const bool Own=C.Session.Get(Page,M.Title)>0;
        const int32 Paint=int32(C.Session.Get(Page,M.Coat));
        const int64 Wins=C.Session.Get(Page,M.Count);
        V.Heading=FString(M.Name)+(Own?TEXT("   /   Your car"):TEXT("   /   Free to borrow"));
        V.Text=FString::Printf(TEXT("%s   \u00a3%d for the full round."),M.Info,M.Pay);
        V.Detail=Wins?FString::Printf(TEXT("Rounds   %lld      Best   %.1f s"),(long long)Wins,
            double(C.Session.Get(Page,M.Best))*.1):TEXT("No completed rounds yet.");
        V.Detail+=Own?FString::Printf(TEXT("\n%s paint   /   Faster charging"),Finishes[Paint]):
                       FString::Printf(TEXT("\nYour wallet   \u00a3%d      Price   \u00a3%d"),C.Hero.Money,M.Price);
        auto* G=UEBMRelayGarage::Find(C.Hero,M.Flight);
        if(!G){V.Hint=TEXT("The car is away. Your records stay with this adventure.");return;}
        V.Hint=Where(C,*G);
        if(!G->Beside(C.Hero)) return;
        if(!Own)
        {
            if(C.Hero.Money>=M.Price && G->CanPaint(1)) V.Offer(TEXT("buy"),
                FString::Printf(TEXT("Buy this %s   /   \u00a3%d"),M.Name,M.Price),true);
            else V.Hint=G->CanPaint(1)?TEXT("Try a delivery to earn more pounds."):TEXT("The paint workshop is unavailable. Driving is free.");
            return;
        }
        for(int32 I=0;I<Colours;++I)
            if(I!=Paint && G->CanPaint(I)) V.Offer(Finishes[I],FString(Finishes[I])+TEXT("   /   Free"));
        return;
    }
}

static FString Use(const FContext& C,const FString& Topic,const FString& Id)
{
    for(const auto& M:Models)
    {
        if(Topic!=M.Title) continue;
        auto* G=UEBMRelayGarage::Find(C.Hero,M.Flight);
        if(!G || !G->Beside(C.Hero) || !C.Session.Writable() || UEBMJourney::Find(C.Hero)!=&C.Session)
            return TEXT("Stand beside the parked car.");
        EBMJourney::FChange T(C.Hero);
        if(!T.Ready()) return T.Reason();
        const bool Own=T.Get(Page,M.Title)!=0;
        if(!Own)
        {
            if(Id!=TEXT("buy") || !G->CanPaint(1)) return TEXT("Check the car before buying.");
            T.Spend(M.Price);
            T.Claim(Page,M.Title);
            T.Give(M.Key);
            T.Set(Page,M.Coat,1);
        }
        else
        {
            int32 Paint=INDEX_NONE;
            for(int32 I=0;I<Colours;++I) if(Id==Finishes[I]) Paint=I;
            if(Paint==INDEX_NONE || !G->CanPaint(Paint) || T.Get(Page,M.Coat)==Paint)
                return TEXT("Choose a different finish.");
            T.Set(Page,M.Coat,Paint);
        }
        if(!T.Commit()) return T.Reason();
        if(!G->Fit(C.Hero)) return TEXT("Saved. Paint will return when the car is ready.");
        return Own?TEXT("Paint changed."):TEXT("Your key is in your bag. You now charge faster at stops.");
    }
    return TEXT("Check your garage.");
}

static EBMJourney::FRegistration Rule({Page,1,&Valid,&Describe,nullptr,&Needs});
static EBMBook::FRegister Chapter({Page,TEXT("Relay Works   /   My cars"),149,&Show,&Use});
}
#endif
