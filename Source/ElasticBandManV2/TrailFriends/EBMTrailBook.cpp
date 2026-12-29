#include "EBMTrail.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMTrail
{
namespace Book
{
bool Valid(const FEBMProgressPage& P,const FInventory&)
{
    int32 Fields=0;
    const auto Get=[&](const TCHAR* Name)
    {
        const int64 V=P.Read(Name);
        if(V>0) ++Fields;
        return V;
    };
    const int64 Home=Get(TEXT("home")),With=Get(TEXT("with")),Seen=Get(TEXT("seen"));
    const int64 Route=Get(TEXT("invite")),Medal=Get(TEXT("medal"));
    return Fields==P.Values.Num() && Home<=7 && With<=3 && Route<=3 && Medal<=1 &&
           (Home&Seen)==Seen && (!With || (Home&Bit(int32(With)-1))) &&
           (bool(Home&4)==bool(Route)) && (Route!=1 || (Seen&3)==3) && (!Medal || Seen==7);
}

int32 Invite(const UEBMJourney& S)
{
    if((S.Get(Page,TEXT("seen"))&3)==3) return 1;
    if(S.Get(TEXT("friends"),TEXT("lantern"))) return 2;
    if(S.Get(TEXT("nightline"),TEXT("look"))) return 3;
    return 0;
}

void Listen(FChange& T,const FFact& F)
{
    if(F.Verb!=TEXT("Gather") || F.Count<1) return;
    const int32 I=int32(T.Get(Page,TEXT("with")))-1;
    const auto* H=T.Hero();
    if(!H || I<0 || I>=3 || F.Subject!=Friends[I].Item || (T.Get(Page,TEXT("seen"))&Bit(I))) return;
    const auto* Guide=H->FindComponentByClass<UEBMTrailFriends>();
    if(Guide && Guide->PointsAt(I,H->Target.Get()))
        T.Set(Page,TEXT("seen"),T.Get(Page,TEXT("seen"))|Bit(I));
}

void Show(const FContext& C,const FString&,FView& V)
{
    const auto* Guide=C.Hero.FindComponentByClass<UEBMTrailFriends>();
    const int32 Have=int32(C.Session.Get(Page,TEXT("home")));
    const int32 Seen=int32(C.Session.Get(Page,TEXT("seen")));
    const int32 Active=int32(C.Session.Get(Page,TEXT("with")))-1;
    const bool Camp=C.At(EStation::Tent);
    V.Tag=TEXT("TRAIL CLUB");
    V.Heading=Active<0?TEXT("A friend for the walk"):
        FString::Printf(TEXT("Out with %s"),Friends[Active].Name);
    if(!Guide)
    {
        V.Text=TEXT("The trail friends are resting at camp.");
        return;
    }
    V.Text=TEXT("Pip follows the scent of bark. Mica spots shiny scrap. Sola finds stone.");
    V.Hint=Active>=0?Guide->Clue():Camp?TEXT("A friend can come along for free."):
           C.Route(EStation::Tent);
    for(int32 I=0;I<3;++I)
    {
        const auto& Pet=Friends[I];
        const bool Owned=(Have&Bit(I))!=0;
        if(!Guide->Ready(I) || I==Active || (!Owned && (!Camp || (I==2 && !Invite(C.Session))))) continue;
        V.Offer(Pet.Id,FString(Owned?TEXT("Walk with "):TEXT("Welcome "))+Pet.Name);
    }
    if(Active>=0) V.Offer(TEXT("rest"),TEXT("Let my friend rest at camp"));
    if(Seen==7)
    {
        if(C.Session.Get(Page,TEXT("medal"))) V.Detail=TEXT("All three wear your Trail Club star.");
        else if(Camp) {V.Offer(TEXT("star"),TEXT("Pin on three Trail Club stars"));V.Detail=TEXT("All three trails complete!");}
        else V.Detail=TEXT("All three trails complete! Return to the tent for a star.");
    }
    else if(!(Have&4) && !Invite(C.Session))
        V.Detail=TEXT("Gather where Pip and Mica point, finish the ferry lamp, or light Meridian to meet Sola.");
    else if(!(Have&4)) V.Detail=TEXT("Sola has followed the lights to camp. Say hello at the tent.");
    else
        V.Detail=FString::Printf(TEXT("Follow the trail   /   %s    %s    %s"),
            Seen&1?TEXT("Pip done"):TEXT("Tree"),Seen&2?TEXT("Mica done"):TEXT("Scrap"),
            Seen&4?TEXT("Sola done"):TEXT("Stone"));
}

FString Use(const FContext& C,const FString&,const FString& Choice)
{
    auto* Guide=C.Hero.FindComponentByClass<UEBMTrailFriends>();
    if(!Guide) return TEXT("Come back to the tent another day.");
    FChange T(C.Hero);
    const int32 Have=int32(T.Get(Page,TEXT("home")));
    if(Choice==TEXT("rest") && T.Get(Page,TEXT("with")))
    {
        T.Set(Page,TEXT("with"),0);
        return T.Commit()?FString(TEXT("See you back at camp!")):T.Reason();
    }
    if(Choice==TEXT("star") && C.At(EStation::Tent) && T.Get(Page,TEXT("seen"))==7)
    {
        T.Claim(Page,TEXT("medal"));
        return T.Commit()?FString(TEXT("Each friend has a star of their own.")):T.Reason();
    }
    for(int32 I=0;I<3;++I)
    {
        if(Choice!=Friends[I].Id || !Guide->Ready(I)) continue;
        if(!(Have&Bit(I)))
        {
            if(!C.At(EStation::Tent)) return TEXT("Say hello at the tent first.");
            if(I==2)
            {
                const int32 Path=Invite(C.Session);
                if(!Path) return TEXT("Try the tree and scrap trails first.");
                T.Set(Page,TEXT("invite"),Path);
            }
            T.Set(Page,TEXT("home"),Have|Bit(I));
        }
        T.Set(Page,TEXT("with"),I+1);
        return T.Commit()?FString::Printf(TEXT("%s is ready to explore."),Friends[I].Name):T.Reason();
    }
    return TEXT("Pick another friend.");
}
static FRegistration Rule({Page,1,&Valid,nullptr,&Listen});
static FRegister Section({Page,TEXT("Trail friends"),81,&Show,&Use});
}
}

