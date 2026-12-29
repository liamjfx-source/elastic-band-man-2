#include "EBMMeadowRound.h"

namespace EBMMeadow
{
static bool Valid(const FEBMProgressPage& Saved,const EBMJourney::FInventory&)
{
    int32 Seen=0;
    for(int32 I=0;I<3;++I)
    {
        const int64 N=Saved.Read(Best(I));
        if(N<0 || N>Limit)return false;
        Seen+=int32(N>0);
    }
    return Seen>0 && Seen==Saved.Values.Num();
}
void FRound::Score(AEBMCharacter& H)
{
    if(!Match(H) || bScored || Index<0 || Index>=3 || Stage!=EPlay::Holed ||
       Shots<1 || Shots>Limit || !InPlay(Ball) || FVector::Dist(Ball,Courses[Index].Hole)>5.)return;
    EBMJourney::FChange T(H);
    if(!T.Ready())return;
    const int64 Was=T.Get(Page,Best(Index));
    if(Was>0 && Was<=Shots)
    {
        bScored=true;
        H.Notify(FString::Printf(TEXT("Hole %d    %d shots   Best %d"),Index+1,Shots,int32(Was)));
        return;
    }
    int32 Prize=Was?0:3;
    if(Shots<=3 && (!Was || Was>3))Prize+=2;
    if(!Was && T.Get(Page,Best((Index+1)%3)) && T.Get(Page,Best((Index+2)%3)))Prize+=5;
    T.Set(Page,Best(Index),Shots);
    if(Prize)T.Pay(Prize);
    T.Emit(TEXT("Golf"),Best(Index),1);
    if(!T.Commit()){H.Notify(T.Reason());return;}
    bScored=true;
    const TCHAR* Call=Shots==1?TEXT("Hole in one!"):Shots==2?TEXT("Birdie!"):
        Shots==3?TEXT("Par!"):TEXT("New best!");
    H.Notify(Prize?FString::Printf(TEXT("%s    %d shots   +\u00a3%d"),Call,Shots,Prize):
        FString::Printf(TEXT("%s    %d shots"),Call,Shots));
}

static FRound* Today(const EBMBook::FContext& C)
{
    auto* Course=AEBMMeadowGolf::Find(C.Hero);
    return Course && UEBMJourney::Find(C.Hero)==&C.Session?Course->Card(C.Hero):nullptr;
}

static void Show(const EBMBook::FContext& C,const FString&,EBMBook::FView& V)
{
    V.Tag=TEXT("Meadow Golf");
    V.Heading=TEXT("Three par threes");
    int32 Total=0,Played=0;
    for(int32 I=0;I<3;++I)
    {
        const int32 N=int32(C.Session.Get(Page,Best(I)));
        V.Detail+=FString::Printf(TEXT("%d  %s     "),I+1,N?*FString::FromInt(N):TEXT("-"));
        if(N){Total+=N;++Played;}
    }
    if(Played==3)V.Detail+=FString::Printf(TEXT("Best total  %d"),Total);
    auto* R=Today(C);
    if(!R){V.Text=TEXT("Visit Meadow Golf by South Link.");return;}
    V.Text=R->Easy?TEXT("One tap lines up your shot. Stand beside the ball, then choose Swing or Putt."):
        TEXT("Tap to start the meter. Tap again in the middle. Left is softer and right is stronger.");
    const int32 Nearby=R->Nearest(C.Hero);
    int32 Closest=0;
    auto Dist=[&](int32 I){return FVector::Dist2D(C.Hero.GetActorLocation(),R->Courses[I].Tee);};
    for(int32 I=1;I<3;++I)if(Dist(I)<Dist(Closest))Closest=I;
    V.Hint=FString::Printf(TEXT("Nearest tee   %d    %.0f m from here"),Closest+1,Dist(Closest)/100.);
    if(R->Stage==EPlay::Holed && !R->bScored)
    {
        V.Text=TEXT("Your ball is in. Finish saving this result here.");
        V.Offer(TEXT("save"),TEXT("Record this score"));
        return;
    }
    if(R->Stage==EPlay::Rest)
    {
        V.Heading=FString::Printf(TEXT("Hole %d    %d shots    %.1f m left"),R->Index+1,R->Shots,R->Metres());
        V.Hint=FString::Printf(TEXT("Ball   %.1f m away     Aim   %s %d"),
            FVector::Dist2D(C.Hero.GetActorLocation(),R->Ball)/100.,
            R->Aim<0?TEXT("left"):R->Aim>0?TEXT("right"):TEXT("straight"),FMath::Abs(R->Aim*5));
        if(R->Aim> -3)V.Offer(TEXT("left"),TEXT("Aim 5 degrees left"));
        if(R->Aim<3)V.Offer(TEXT("right"),TEXT("Aim 5 degrees right"));
        if(R->Aim)V.Offer(TEXT("centre"),TEXT("Aim for the flag"));
        V.Offer(TEXT("end"),TEXT("Leave this hole"),true);
    }
    if(R->Stage==EPlay::Rest || R->Stage==EPlay::Holed || R->Stage==EPlay::Waiting)
    {
        V.Offer(TEXT("mode"),R->Easy?TEXT("Try the power meter"):TEXT("Use one tap"));
        if(Nearby!=INDEX_NONE)
            V.Offer(Best(Nearby),FString::Printf(TEXT("Tee off at hole %d"),Nearby+1),R->Stage==EPlay::Rest && R->Shots>0);
    }
    else V.Text=TEXT("Return to the course to finish this shot.");
}
static FString Use(const EBMBook::FContext& C,const FString&,const FString& Pick)
{
    auto* R=Today(C);
    if(!R || !EBMBook::Ready(C.Hero))return TEXT("Stand still on the course.");
    if(R->Stage==EPlay::Holed && !R->bScored)
    {
        if(Pick==TEXT("save"))R->Score(C.Hero);
        return R->bScored?TEXT("Recorded. Try another tee."):TEXT("Keep this result open to try again.");
    }
    if(R->Stage!=EPlay::Rest && R->Stage!=EPlay::Waiting && R->Stage!=EPlay::Holed)
        return TEXT("Finish this shot first.");
    if(Pick==TEXT("mode"))
    {
        R->Easy=!R->Easy;
        return R->Easy?TEXT("One tap is on."):TEXT("Tap twice to set your own power.");
    }
    const int32 Tee=R->Nearest(C.Hero);
    if(Tee!=INDEX_NONE && Pick==Best(Tee))
    {
        R->Begin(Tee);
        return TEXT("Walk beside the ball to play.");
    }
    if(R->Stage!=EPlay::Rest)return TEXT("Find a tee.");
    if(Pick==TEXT("end")){R->Reset();return TEXT("Left the hole. Visit a tee to begin again.");}
    if(Pick==TEXT("left") && R->Aim> -3)--R->Aim;
    else if(Pick==TEXT("right") && R->Aim<3)++R->Aim;
    else if(Pick==TEXT("centre"))R->Aim=0;
    else return TEXT("Choose an aim again.");
    return TEXT("Aim set for this shot.");
}
static EBMJourney::FRegistration GolfRule({Page,1,&Valid,nullptr,nullptr,nullptr});
static EBMBook::FRegister GolfChapter({Page,TEXT("Meadow Golf   /   Scorecard"),140,&Show,&Use});
}
