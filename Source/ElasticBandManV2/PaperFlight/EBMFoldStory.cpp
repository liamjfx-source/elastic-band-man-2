#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMFoldStory.h"
#include "EngineUtils.h"

namespace EBMFold
{
using EBMBook::FContext;
using EBMBook::FView;
using EBMBook::EStation;

static bool Validate(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    const int64 End=P.Read(TEXT("end")),Rest=P.Read(TEXT("rest"));
    if(P.Read(TEXT("start"))!=1 || End>2 || Rest>1) return false;
    int32 N=0;
    for(const auto& Spec:Flock)
    {
        const int64 V=P.Read(Spec.Id);
        if(V>2) return false;
        N+=V>0;
    }
    return (!End || N==Count) && P.Values.Num()==1+N+int32(End>0)+int32(Rest>0);
}

AEBMNode* Site(AEBMCharacter& H,int32 Index)
{
    if(!H.GetWorld() || Index<0 || Index>=Count) return nullptr;
    const auto& Spec=Flock[Index];
    const FName Tag(Spec.Mark);
    AEBMNode* One=nullptr;
    for(TActorIterator<AEBMNode> It(H.GetWorld());It;++It)
    {
        if(!It->ActorHasTag(Tag)) continue;
        if(One || It->Kind!=Spec.Kind) return nullptr;
        One=*It;
    }
    // The tree, stone and metal are landmarks only. Gathering, depleted
    // visuals and respawn stay with the real resource, independent of us.
    return One;
}

bool BringHome(AEBMCharacter& Hero,UEBMJourney& Run,int32 Index,bool Air,FString& Note)
{
    if(Index<0 || Index>=Count || UEBMJourney::Find(Hero)!=&Run || !Run.Writable() ||
       !Active(Run) || Run.Get(Page,Flock[Index].Id)) return false;
    const auto& Spec=Flock[Index];
    EBMJourney::FChange T(Hero);
    if(!T.Ready() || T.Get(Page,Spec.Id)) return false;
    T.Set(Page,Spec.Id,Air?2:1);
    T.Emit(TEXT("Swallow"),Spec.Id);
    if(!T.Commit()){Note=T.Reason();return false;}
    Note=FString::Printf(TEXT("%s is safe. The wing says %s.  %d / %d"),Spec.Name,Spec.Word,Saved(Run),Count);
    if(Saved(Run)==Count) Note+=TEXT(" Return to your tent to write back.");
    return true;
}

static FString Turn(const FContext& C,const FBird& Spec,const FVector& At)
{
    const FVector Vector=At-C.Hero.GetActorLocation();
    if(Vector.ContainsNaN()) return TEXT("Try the post at the village.");
    if(Vector.Size2D()<CallRadius) return TEXT("Stand still on the paper ring until the bird lands.");
    const double A=FMath::UnwindDegrees(Vector.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    const TCHAR* Dir=FMath::Abs(A)<30.?TEXT("ahead"):FMath::Abs(A)>150.?TEXT("behind you"):
        A<0.?TEXT("to your left"):TEXT("to your right");
    return FString::Printf(TEXT("Near %s, %.0f m %s as your hero stands."),Spec.Place,Vector.Size2D()*.01,Dir);
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    const auto& Run=C.Session;
    const auto* Wing=C.Hero.FindComponentByClass<UEBMPaperFlight>();
    const bool Tent=C.At(EStation::Tent);
    const int64 Letter=Run.Get(TEXT("letter"),TEXT("end"));
    const int64 End=Run.Get(Page,TEXT("end"));
    const bool Rest=Run.Get(Page,TEXT("rest"))!=0;
    V.Tag=TEXT("WOODLAND   /   RETURN ADDRESS");
    V.Hint=C.Route(EStation::Tent);
    if(!Run.Get(Page,TEXT("start")))
    {
        V.Heading=TEXT("A stamp with no letter");
        V.Text=Letter==1?TEXT("June sends a newspaper clipping. Under your name is a tiny stamp. It has three holes shaped like birds."):
               Letter==2?TEXT("Your map came back with three paper swallows drawn on it. All three just flew off the page."):
               TEXT("A stamp fell out of the tent flap. It says Platform Zero. Three paper birds broke loose and scattered through the woods.");
        V.Detail=TEXT("Find their message in any order. No timer. Either way home earns the same reward.");
        if(Tent) V.Offer(TEXT("start"),TEXT("Turn the stamp over"));
        return;
    }
    if(End)
    {
        V.Heading=End==1?TEXT("The smallest post office"):TEXT("The morning edition");
        V.Text=End==1?TEXT("A reply in tiny letters arrived at camp. \"I have picked a name. Please write to Finch.\" The post box is a folded leaf."):
            TEXT("June prints a blank bird in every paper. Fold it and a note appears under its wing. \"Hello. My name is Finch.\"");
        V.Detail=FString::Printf(TEXT("Home safely   %d / %d      Caught in the air   %d      Earned   \u00a314"),Saved(Run),Count,Saved(Run,true));
        if(Tent && Wing) V.Offer(Rest?TEXT("show"):TEXT("away"),Rest?TEXT("Let the flock fly at camp"):TEXT("Fold the flock away"));
        if(Tent && !Rest) V.Hint=End==1?TEXT("The birds share a roost if there is room at camp."):TEXT("The birds can deliver the news if there is room at camp.");
        return;
    }
    if(Rest)
    {
        V.Heading=TEXT("The stamp is in your pocket");
        V.Text=TEXT("Your birds are safe. Open the stamp at the tent to carry on.");
        if(Tent) V.Offer(TEXT("show"),TEXT("Unfold the stamp"));
        return;
    }
    if(Saved(Run)==Count)
    {
        V.Heading=TEXT("PLEASE WRITE BACK");
        V.Text=TEXT("\"They call me a number at Platform Zero. Can I pick my own name?\" A tiny feather is tucked in with the question.");
        V.Detail=Run.Get(TEXT("press"),TEXT("printed"))?TEXT("June knows the case. Either way, your reply earns \u00a314."):
            TEXT("Either reply earns \u00a314. You can still investigate Platform Zero later.");
        if(Tent)
        {
            V.Offer(TEXT("nest"),TEXT("Write privately and open a tiny post office"),true);
            V.Offer(TEXT("print"),TEXT("Ask June to print a secret folded reply"),true);
        }
        return;
    }
    V.Heading=FString::Printf(TEXT("The missing words    %d / %d"),Saved(Run),Count);
    V.Text=TEXT("Jump or stretch through a bird. Or stand still on its paper ring for two seconds. You can mix both ways.");
    int32 Next=INDEX_NONE;
    FString Words;
    for(int32 I=0;I<Count;++I)
    {
        const auto& Spec=Flock[I];
        const bool Home=Run.Get(Page,Spec.Id)!=0;
        Words+=Home?Spec.Word:TEXT("___");
        Words+=TEXT("  ");
        if(Home) continue;
        if(Next==INDEX_NONE || Topic==Spec.Id) Next=I;
        V.Link(Spec.Id,FString::Printf(TEXT("Find %s by %s"),Spec.Name,Spec.Place));
    }
    if(Next==INDEX_NONE) return;
    const auto& Spec=Flock[Next];
    if(Next==1 && Run.Get(TEXT("river"),TEXT("end"))==2) Words+=TEXT("  Penny taps on the clinic window.");
    if(Next==0 && Run.Get(TEXT("river"),TEXT("end"))==1) Words+=TEXT("  Penny splashes by the mill.");
    V.Detail=Words;
    FVector Position;
    const bool Visible=Wing && Wing->Ring(Next,Position);
    auto* Node=Visible?nullptr:Site(C.Hero,Next);
    if(Visible) V.Hint=Turn(C,Spec,Position);
    else if(Node) V.Hint=FString::Printf(TEXT("Look for %s near %s."),Spec.Name,Spec.Place);
    else V.Hint=TEXT("This part of the wood has not appeared.");
    // A blocked or streamed out ring need not strand the story. The
    // fallback still requires a real, distinct, nearby station and a choice.
    if(!Visible && Wing && Wing->NeedsRelay(Next))
    {
        V.Detail+=FString::Printf(TEXT("  Ring missing? Try %s."),EBMBook::Location(Spec.Relay));
        V.Hint=C.Route(Spec.Relay);
        if(C.At(Spec.Relay))
            V.Offer(FString(TEXT("call."))+Spec.Id,FString::Printf(TEXT("Call %s from the village post"),Spec.Name),true);
    }
    if(Tent) V.Offer(TEXT("away"),TEXT("Put the stamp away and keep my place"));
}
static FString Use(const FContext& C,const FString&,const FString& Action)
{
    if(!EBMBook::Ready(C.Hero) || UEBMJourney::Find(C.Hero)!=&C.Session) return TEXT("Stop for a moment and try again.");
    const auto* Wing=C.Hero.FindComponentByClass<UEBMPaperFlight>();
    if(!Wing) return TEXT("The swallows need their Woodland scenery.");
    if(Active(C.Session))
    {
        for(int32 I=0;I<Count;++I)
        {
            const auto& Spec=Flock[I];
            if(Action!=FString(TEXT("call."))+Spec.Id) continue;
            FVector P;
            if(!C.At(Spec.Relay) || Wing->Ring(I,P) || !Wing->NeedsRelay(I))
                return TEXT("Check the paper ring again.");
            FString Note;
            if(BringHome(C.Hero,C.Session,I,false,Note) || !Note.IsEmpty()) return Note;
            return TEXT("This bird is already on its way.");
        }
    }
    if(!C.At(EStation::Tent)) return TEXT("Bring the stamp to your tent.");
    EBMJourney::FChange T(C.Hero);
    auto Done=[&](const TCHAR* Line)->FString{return T.Commit()?FString(Line):T.Reason();};
    if(!T.Get(Page,TEXT("start")))
    {
        if(Action!=TEXT("start")) return TEXT("Open the stamp first.");
        T.Claim(Page,TEXT("start"));
        return Done(TEXT("The stamp says Ink, Zip and Skim. Look by the log, stone and scrap."));
    }
    if(Action==TEXT("away") && !T.Get(Page,TEXT("rest")))
    {
        T.Claim(Page,TEXT("rest"));
        return Done(TEXT("The paper folds away. Your place is safe."));
    }
    if(Action==TEXT("show") && T.Get(Page,TEXT("rest")))
    {
        T.Set(Page,TEXT("rest"),0);
        return Done(TEXT("The stamp opens like a pair of wings."));
    }
    if(Active(C.Session) && Saved(C.Session)==Count && (Action==TEXT("nest") || Action==TEXT("print")))
    {
        T.Set(Page,TEXT("end"),Action==TEXT("nest")?1:2);
        T.Pay(14);
        T.Emit(TEXT("Mission"),TEXT("Return address"));
        return Done(TEXT("A feather lands in your hand. Your reply earned \u00a314. Save to keep it."));
    }
    return TEXT("The stamp changed. Check the new page.");
}

static EBMJourney::FRegistration SwallowRule({Page,1,&Validate,nullptr,nullptr});
static EBMBook::FRegister SwallowBook({Page,TEXT("Return address"),11,&Show,&Use});
}
#endif
