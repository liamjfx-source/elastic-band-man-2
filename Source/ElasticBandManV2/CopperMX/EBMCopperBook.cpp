#include "EBMCopperMeet.h"

namespace EBMCopper
{
static int32 Medal(int64 Ms)
{
    if(Ms<=0)return 0;
    return Ms<=30000?3:Ms<=42000?2:1;
}
static int32 Purse(int64 Ms)
{
    constexpr int32 Pounds[]={0,6,11,19};
    return Pounds[Medal(Ms)];
}
static const TCHAR* Tier(int64 Ms)
{
    constexpr const TCHAR* Colours[]={TEXT("No time yet"),TEXT("Bronze"),TEXT("Silver"),TEXT("Gold")};
    return Colours[Medal(Ms)];
}
static bool Valid(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    const int64 Ms=P.Read(TEXT("best"));
    const int64 Jump=P.Read(TEXT("flight"));
    return Ms>=7000 && Ms<=7200000 && (Jump==0 || Jump==1) && P.Values.Num()==1+int32(Jump);
}

void FMeet::Finish(AEBMCharacter& H,double Seconds)
{
    if(!Same(H) || !FMath::IsFinite(Seconds) || Seconds<7. || Seconds>7200.)return;
    const int32 Time=FMath::RoundToInt(Seconds*1000.);
    EBMJourney::FChange T(H);
    if(!T.Ready()){H.Notify(TEXT("Lap finished. The scorecard could not be opened."));return;}
    const int64 Old=T.Get(Page,TEXT("best"));
    const bool Flight=Hops>0 && !T.Get(Page,TEXT("flight"));
    const bool Faster=!Old || Time<Old;
    const int32 Win=(Faster?Purse(Time)-Purse(Old):0)+(Flight?3:0);
    if(Faster || Flight)
    {
        if(Faster)T.Set(Page,TEXT("best"),Time);
        if(Flight)T.Set(Page,TEXT("flight"),1);
        if(Win)T.Pay(Win);
        T.Emit(TEXT("Circuit"),TEXT("Copper MX"));
        if(!T.Commit()){H.Notify(T.Reason());return;}
    }
    const FString Note=Win?FString::Printf(TEXT("+\u00a3%d"),Win):
        Faster?FString(TEXT("Personal best!")):FString(TEXT("Lap complete!"));
    H.Notify(FString::Printf(TEXT("%.2f s    %s    %s"),Seconds,Tier(Time),*Note));
}

static void Show(const EBMBook::FContext& C,const FString&,EBMBook::FView& V)
{
    V.Tag=TEXT("Copper MX");
    V.Heading=TEXT("Dirt bike time trial");
    V.Text=TEXT("Borrow a bike for free. Ride between the markers and follow the glowing arrow for one lap.");
    const auto Ms=C.Session.Get(Page,TEXT("best"));
    V.Detail=Ms?FString::Printf(TEXT("Best   %.2f s    %s    %s"),double(Ms)/1000.,Tier(Ms),
        C.Session.Get(Page,TEXT("flight"))?TEXT("Air badge"):TEXT("No air badge")):
        FString(TEXT("Finish for bronze. Silver at 42 s. Gold at 30 s."));
    auto* A=AEBMCopperMX::Find(C.Hero);
    if(!A){V.Hint=TEXT("Visit the track at Copper Works.");return;}
    auto* M=A->Event();
    if(M->Same(C.Hero))
    {
        V.Text=TEXT("Move to ride. Run for more speed. Keep straight on the ramps and let go to brake.");
        V.Hint=TEXT("A safe jump and a finished lap win the air badge. Jumps are optional.");
        V.Offer(TEXT("park"),TEXT("Return bike and leave trial"),true);
        return;
    }
    if(UEBMRideClub::Other(C.Hero) || UEBMRideClub::Chosen(C.Hero)!=INDEX_NONE)
        V.Hint=TEXT("Pack other wheels or your pogo stick first.");
    else if(!M->Track.AtStart(C.Hero))
        V.Hint=FString::Printf(TEXT("Stand just behind the chequered posts at Copper Works.   %.0f m"),
            FVector::Dist2D(C.Hero.GetActorLocation(),M->Track.Gate[0].P)/100.);
    else
    {
        V.Hint=TEXT("Close the book to ride. Move to start the clock.");
        V.Offer(TEXT("start"),TEXT("Borrow dirt bike"));
    }
}
static FString Use(const EBMBook::FContext& C,const FString&,const FString& Pick)
{
    auto* A=AEBMCopperMX::Find(C.Hero);
    if(!A || !EBMBook::Ready(C.Hero) || UEBMJourney::Find(C.Hero)!=&C.Session)
        return TEXT("Stop at the track first.");
    if(Pick==TEXT("start") && A->Ride(C.Hero))return TEXT("Bike ready. Close the book and ride through the start.");
    if(Pick==TEXT("park") && A->Return(C.Hero))return TEXT("Parked. Come back whenever you like.");
    return TEXT("Stand just behind the start with your other gear packed.");
}
static EBMJourney::FRegistration TrialRule({Page,1,&Valid,nullptr,nullptr,nullptr});
static EBMBook::FRegister MXChapter({Page,TEXT("Copper MX   /   Dirt bike"),141,&Show,&Use});
}
