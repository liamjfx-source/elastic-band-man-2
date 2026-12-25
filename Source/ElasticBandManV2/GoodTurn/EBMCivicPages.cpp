#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMCivic.h"

namespace EBMCivic
{
static bool Check(const FEBMProgressPage& Page,const EBMJourney::FInventory&)
{
    for(const auto& Entry:Page.Values)
    {
        if(Entry.Value<1) return false;
        if(Entry.Key.Equals(TEXT("bell"),ESearchCase::CaseSensitive))
        {
            if(Entry.Value>Total) return false;
        }
        else if(Entry.Key.Equals(TEXT("lamps"),ESearchCase::CaseSensitive) ||
                Entry.Key.Equals(TEXT("damage"),ESearchCase::CaseSensitive))
        {
            if(Entry.Value>All) return false;
        }
        else return false;
    }
    return true;
}

bool Impact(AEBMCharacter& Hero,int32 Id,FString& Alert)
{
    if(!Valid(Id)) return false;
    FChange Tx(Hero);
    FReport Before(Tx);
    if(!Tx.Ready() || Before.Chipped(Id)) return false;
    Tx.Set(Domain,TEXT("damage"),Before.Damage|(1<<Id));
    const int32 Level=FReport(Tx).Level();
    if(!Tx.Commit()) return false;
    UEBMGoodTurn::Redraw(Hero);
    Alert=FString::Printf(TEXT("Cracked lamp   |   Wanted %d/3   |   Stop and repair for free"),Level);
    return true;
}

namespace Page
{
using EBMBook::FContext;
using EBMBook::FView;

static FString Id(const TCHAR* What,int32 Index)
{
    return FString::Printf(TEXT("%s.%d"),What,Index);
}

static void Notices(const FReport& Report,FView& View)
{
    View.Heading=TEXT("Police   /   Officer Grace");
    if(!Report.Level())
    {
        View.Text=TEXT("All clear. These bells belong to everyone. Keep the posts safe for people riding home.");
        View.Detail=TEXT("If a car clips a post, stop safely. Step out and offer to fix the lamp for free.");
        return;
    }
    View.Text=TEXT("Let's put things right. Return the bell at any post. Fix a cracked lamp there for free. At the tent you can help my team with every repair.");
    View.Detail=FString::Printf(TEXT("Cracked lamps   %d      Bell to return   %s"),
        FReport::Count(Report.Damage),Report.Bell?Labels[Report.Bell-1]:TEXT("None"));
    View.Hint=TEXT("Nothing comes out of your wallet unless you choose to pay.");
}

static void List(const FContext& Context,const FScene& Scene,const FReport& Report,bool City,FView& View)
{
    const int32 Start=City?Village:0,End=City?Total:Village;
    View.Heading=City?TEXT("Meridian   /   Six beacons"):TEXT("Woodland   /   Night riders");
    View.Text=City?TEXT("Find the six public cycle posts beside the forecourts. Switch on their lights for a one-time \u00a312 thank you."):
        TEXT("The last riders set off after dark. Start the light on each of the three blue cycle posts for a one-time \u00a36 thank you.");
    if(City && !Scene.Admitted())
        View.Text=TEXT("The city route is closed here. Your stamps are safe. The Woodland tent can handle repairs.");
    int32 Next=INDEX_NONE;
    for(int32 I=Start;I<End;++I)
    {
        if(Next==INDEX_NONE && (Report.Chipped(I)||!Report.Lit(I)||Report.Empty(I))) Next=I;
        const auto* What=Report.Chipped(I)?TEXT("Repair"):Report.Empty(I)?TEXT("Bell missing"):
                         Report.Lit(I)?TEXT("On"):TEXT("Off");
        View.Detail+=FString(Labels[I])+TEXT("   /   ")+What;
        if(I+1<End) View.Detail+=(I-Start)%2?TEXT("\n"):TEXT("       ");
    }
    if(Next==INDEX_NONE) View.Hint=TEXT("All lights on. You have been paid for this route.");
    else if(Scene.Current(Context.Hero,Next))
    {
        const auto& P=Scene.Posts[Next];
        const int32 Metres=FMath::Max(1,FMath::RoundToInt(FVector::Dist2D(P.Foot,Context.Hero.GetActorLocation())*.01));
        View.Hint=FString::Printf(TEXT("%s   /   %d m to the blue cycle post"),Labels[Next],Metres);
    }
    else if(!City) View.Hint=Context.Route(Local[Next])+TEXT(" Look outside for a blue cycle post.");
    else if(Scene.Admitted()) View.Hint=TEXT("Visit the forecourt on foot and find a clear post.");
}

static void Choices(const FContext& Context,const FScene& Scene,const FReport& Report,FView& View)
{
    const int32 Here=Scene.Beside(Context.Hero);
    const bool AtCamp=Context.At(EStation::Tent);
    if(Here!=INDEX_NONE)
    {
        if(Report.Chipped(Here))
            View.Offer(Id(TEXT("repair"),Here),TEXT("Clip in the spare lamp cover for free"));
        else if(!Report.Lit(Here) && !Report.Empty(Here))
            View.Offer(Id(TEXT("start"),Here),FString(TEXT("Switch on   /   "))+Labels[Here]);
        if(!Report.Bell && !Report.Chipped(Here))
            View.Offer(Id(TEXT("take"),Here),FString::Printf(
                TEXT("Take the public bell without asking   /   Wanted %d of 3"),FMath::Min(3,Report.Level()+1)),true);
    }
    if(Here==INDEX_NONE && !AtCamp) return;
    if(Report.Bell) View.Offer(TEXT("return"),TEXT("Hand the bell back to Officer Grace"));
    if(AtCamp && Report.Damage)
        View.Offer(TEXT("help"),TEXT("Help the repair crew at camp for free"),true);
    if(Report.Damage) View.Offer(TEXT("pay"),
        FString::Printf(TEXT("Pay the \u00a3%d fine for all repairs"),Report.Fee()),true);
}

static void Show(const FContext& Context,const FString& Topic,FView& View)
{
    const FReport Report(Context.Session);
    View.Tag=FString::Printf(TEXT("CYCLE POSTS   /   POLICE   /   WANTED %d OF 3"),Report.Level());
    const auto* Scene=UEBMGoodTurn::Board(Context.Hero);
    if(!Scene)
    {
        View.Heading=TEXT("Public cycle posts");
        View.Text=TEXT("The service is closed. Your saved lights and notices are safe.");
        return;
    }
    if(Topic==TEXT("officer")) Notices(Report,View);
    else if(Topic==TEXT("wood") || Topic==TEXT("city")) List(Context,*Scene,Report,Topic==TEXT("city"),View);
    else
    {
        const int32 Here=Scene->Beside(Context.Hero);
        View.Heading=Valid(Here)?FString(Labels[Here]):FString(TEXT("Light the way home"));
        View.Text=Report.Level()?TEXT("Officer Grace has a message. Return a bell or fix a lamp for free. You can also help the crew back at camp."):
            TEXT("Each public post has a bike pump, bell and safety light. Walk up and switch on the lights to help riders find their way home.");
        View.Detail=FString::Printf(TEXT("Woodland   %d / %d      Meridian   %d / %d      Damaged   %d"),
            FReport::Count(Report.Lamps&First),Village,FReport::Count(Report.Lamps&Second),Town,FReport::Count(Report.Damage));
        View.Hint=Valid(Here)?TEXT("Stand still to work. The brass bell stays on the post."):Context.Route(EStation::Tent);
        View.Link(TEXT("officer"),Report.Level()?TEXT("Police   /   Put things right"):TEXT("Talk to Officer Grace"));
        View.Link(TEXT("wood"),TEXT("Woodland   /   Night riders"));
        if(Scene->Admitted() || (Report.Lamps&Second) || (Report.Damage&Second) || Report.Bell>Village)
            View.Link(TEXT("city"),TEXT("Meridian   /   Six beacons"));
    }
    Choices(Context,*Scene,Report,View);
}

static FString Use(const FContext& Context,const FString&,const FString& Action)
{
    const auto* Scene=UEBMGoodTurn::Board(Context.Hero);
    if(!Scene || !EBMBook::Ready(Context.Hero)) return TEXT("Stand still on foot first.");
    const int32 Here=Scene->Beside(Context.Hero);
    const bool AtCamp=Context.At(EStation::Tent);
    if(!Valid(Here) && !AtCamp) return TEXT("Step closer to the post or return to the tent.");
    FChange Tx(Context.Hero);
    if(!Tx.Ready()) return Tx.Reason();
    const FReport Was(Tx);
    auto Finish=[&](const TCHAR* Text)->FString
    {
        const int32 Level=FReport(Tx).Level();
        if(!Tx.Commit()) return Tx.Reason();
        UEBMGoodTurn::Redraw(Context.Hero);
        if(Level) return FString::Printf(TEXT("%s   /   Wanted %d of 3"),Text,Level);
        return Was.Level()?FString(Text)+TEXT("   /   All clear."):FString(Text);
    };
    if(Action==TEXT("return") && Was.Bell)
    {
        Tx.Set(Domain,TEXT("bell"),0);
        return Finish(TEXT("Thanks for returning the bell."));
    }
    if(Was.Damage && (Action==TEXT("pay") || (Action==TEXT("help") && AtCamp)))
    {
        const bool Pay=Action==TEXT("pay");
        if(Pay && !Tx.Spend(Was.Fee())) return TEXT("Keep your money. Help the crew for free at camp.");
        Tx.Set(Domain,TEXT("damage"),0);
        return Finish(Pay?TEXT("Fine paid. Lamps repaired."):TEXT("You helped the crew fix every cracked lamp."));
    }
    if(Valid(Here))
    {
        if(Action==Id(TEXT("repair"),Here) && Was.Chipped(Here))
        {
            Tx.Set(Domain,TEXT("damage"),Was.Damage&~(1<<Here));
            return Finish(TEXT("Spare cover fitted. Thank you!"));
        }
        if(Action==Id(TEXT("take"),Here) && !Was.Bell && !Was.Chipped(Here))
        {
            // Public property is held in this case alone. It never becomes
            // a saleable item and cannot be duplicated by selling or dying.
            Tx.Set(Domain,TEXT("bell"),Here+1);
            return Finish(TEXT("That bell belongs here. Please bring it back."));
        }
        if(Action==Id(TEXT("start"),Here) && !Was.Lit(Here) && !Was.Chipped(Here) && !Was.Empty(Here))
        {
            const int32 Done=Was.Lamps|(1<<Here);
            const int32 Group=Here<Village?First:Second;
            Tx.Set(Domain,TEXT("lamps"),Done);
            if((Done&Group)==Group)
            {
                Tx.Pay(Here<Village?6:12);
                Tx.Emit(TEXT("Mission"),Here<Village?TEXT("Night riders"):TEXT("Six beacons"));
                return Finish(Here<Village?TEXT("All three lit. You earned \u00a36."):TEXT("All six lit. You earned \u00a312."));
            }
            return Finish(TEXT("Another light for the riders."));
        }
    }
    return TEXT("That post changed. Check the page again.");
}

static EBMJourney::FRegistration Rules({Domain,1,&Check});
static EBMBook::FRegister Section({Domain,TEXT("Cycle posts   /   Officer Grace"),107,&Show,&Use});
}
}
#endif

