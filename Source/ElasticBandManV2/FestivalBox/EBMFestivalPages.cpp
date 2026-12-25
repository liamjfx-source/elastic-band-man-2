#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMFestivalRules.h"

namespace EBMFeast::Pages
{
using namespace EBMBook;
using namespace EBMJourney;

static bool Check(const FEBMProgressPage& P,const FInventory&)
{
    int32 Fields=0;
    const auto Value=[&](const TCHAR* Name)
    {
        const int64 V=P.Read(Name);
        Fields+=V!=0;
        return V<0 || V>7 ? 99 : int32(V);
    };
    const int32 Active=Value(TEXT("active")),Show=Value(TEXT("show")),Won=Value(TEXT("won"));
    if(Active>3 || Show>3 || Won>7 || (Active && (Won&(1<<(Active-1)))) ||
       (Show && !(Won&(1<<(Show-1))))) return false;
    for(int32 I=1;I<=3;++I)
    {
        const int32 N=Value(Keys[I]);
        if(N>End[I] || (I==3 && N>3 && N<7) ||
           ((Won&(1<<(I-1))) && N!=End[I])) return false;
    }
    return P.Values.Num()==Fields;
}

// The real #145 resource owner emits these facts only after a successful
// stack change. Trading, opening a menu or owning the stock earns no credit.
static void Gather(FChange& Tx,const FFact& Fact)
{
    if(Fact.Verb!=TEXT("Gather") || Fact.Count<1 || Read(Tx,TEXT("active"))!=3 ||
       !Tx.Hero() || !Tx.Hero()->FindComponentByClass<UEBMFestivalBox>()) return;
    const int32 Bit=Fact.Subject==TEXT("Logs")?1:Fact.Subject==TEXT("Scrap metal")?2:0;
    const int32 Was=Read(Tx,Keys[3]);
    if(Bit && !(Was&Bit) && Tx.Items(Fact.Subject)>0)
        Tx.Set(Domain,Keys[3],Was|Bit);
}

static FString Next(const FContext& C,int32 Model)
{
    if(auto* Box=C.Hero.FindComponentByClass<UEBMFestivalBox>())
    {
        if(auto* Prop=Box->Prop(Model))
        {
            if(Near(C.Hero,Model)) return TEXT("You are close enough. Look at the pattern.");
            const FVector D=Prop->GetActorLocation()-C.Hero.GetActorLocation();
            const int32 M=FMath::Max(1,FMath::RoundToInt(D.Size2D()*.01));
            return FString::Printf(TEXT("Look beside %s   /   %d m"),Location(Where[Model]),M);
        }
    }
    return C.Route(Where[Model])+TEXT(" Look around the outside. Resume to let the decorations appear.");
}

static void Shelf(const FContext& C,FView& V)
{
    const int32 Current=Read(C.Session,TEXT("active")),Month=Featured(FDateTime::UtcNow());
    V.Heading=TEXT("The festival box");
    V.Text=TEXT("Nell found a box of unfinished decorations. Open a story by the tent. Switch stories there whenever you like. Each keeps its place.");
    V.Detail=Current>=1 && Current<=3?FString(TEXT("Working on   /   "))+Titles[Current]:C.Route(EStation::Tent);
    V.Hint=TEXT("All year round. Each finished story pays \u00a310 once.");
    auto Link=[&](int32 I)
    {
        const TCHAR* Mark=Earned(C.Session,I)?TEXT("Won"):Current==I?TEXT("Playing"):
                          I==Month?TEXT("In season"):TEXT("Choose");
        V.Link(Keys[I],FString(Titles[I])+TEXT("   /   ")+Mark);
    };
    if(Current>=1 && Current<=3) Link(Current);
    if(Month && Month!=Current) Link(Month);
    for(int I=1;I<=3;++I) if(I!=Current && I!=Month) Link(I);
}

static void Show(const FContext& C,const FString& Topic,FView& V)
{
    V.Tag=TEXT("WOODLAND   /   FESTIVALS");
    const int32 I=Number(Topic);
    const auto& Run=C.Session;
    if(!C.Hero.FindComponentByClass<UEBMFestivalBox>())
    {
        V.Heading=TEXT("The festival box");
        V.Text=TEXT("The decorations have not arrived in this area. Any stamps you earned are safe.");
        return;
    }
    if(!I){Shelf(C,V);return;}
    V.Heading=Titles[I];
    const int32 Active=Read(Run,TEXT("active")),Score=Read(Run,Keys[I]);
    if(Earned(Run,I))
    {
        const TCHAR* Gifts[]={TEXT(""),TEXT("basket of eggs"),TEXT("cat lantern"),TEXT("winter tree")};
        const bool Placed=!Active && Read(Run,TEXT("show"))==I;
        V.Text=FString(TEXT("You earned a stamp and \u00a310. You can display your "))+Gifts[I]+TEXT(" beside the tent.");
        V.Detail=Active?TEXT("Put the current story away to see your display."):C.Route(EStation::Tent);
        if(!Active && C.At(EStation::Tent)) V.Offer(Placed?TEXT("hide"):TEXT("show"),
            Placed?TEXT("Pack up the display"):TEXT("Put it beside my tent"));
        return;
    }
    if(Active!=I)
    {
        const TCHAR* Pitch[]={TEXT(""),TEXT("Three painted eggs rolled out of Nell's basket. Find the bee, the sunrise and the leaf in any order."),
            TEXT("The last ferry needs three lanterns. Follow the moon, the star and the leaf to light its way."),
            TEXT("A fir tree is waiting at camp. Save a tiny shaving of wood and a metal curl for the star on top.")};
        V.Text=Pitch[I];
        V.Detail=C.Route(EStation::Tent);
        if(C.At(EStation::Tent))
            V.Offer(TEXT("open"),Active?TEXT("Switch stories and keep my progress"):
                    Score?TEXT("Carry on with this story"):TEXT("Open this story"),Active!=0);
        return;
    }
    if(Score==End[I])
    {
        V.Text=I==1?TEXT("Three little gardens, all back in the basket. Nell can take them to the spring fair."):
            I==2?TEXT("The ferry can see all three lights. A tiny cat is waiting for you beside the box."):
                 TEXT("You folded the metal into a star. Find the little fir by the tent and put it on top.");
        V.Detail=I==3?Next(C,LittleFir):C.Route(EStation::Tent);
        if(I==3?Near(C.Hero,LittleFir):C.At(EStation::Tent))
            V.Offer(TEXT("finish"),I==3?TEXT("Place the star and collect \u00a310"):TEXT("Bring the box home and collect \u00a310"));
    }
    else if(I==1)
    {
        const TCHAR* Clues[]={TEXT("I turn logs into planks."),TEXT("I keep your loose finds safe."),
                              TEXT("I help people get better.")};
        int32 Missing=0;
        for(int32 J=0;J<3;++J) if(!(Score&(1<<J)))
        {
            ++Missing;
            const FString Name=Eggs[J];
            if(Near(C.Hero,J)) V.Offer(FString::Printf(TEXT("egg%d"),J),TEXT("Pick up the ")+Name+TEXT(" egg"));
            else V.Detail+=Name+TEXT("   /   ")+Clues[J]+TEXT("\n");
        }
        V.Text=FString::Printf(TEXT("%d of 3 eggs in your basket. Look for painted eggs beside the Woodland stops."),3-Missing);
        V.Hint=TEXT("Stand beside one and turn back to this page.");
    }
    else if(I==2)
    {
        const int32 Wanted=Lanterns[Score];
        V.Text=FString::Printf(TEXT("Moon, star, leaf. Find the %s lantern next. Each lantern joins the ferry when you light it."),Signs[Wanted-MoonLamp]);
        V.Detail=Next(C,Wanted);
        for(int32 J=Score;J<3;++J)
        {
            const int32 Model=Lanterns[J];
            if(Near(C.Hero,Model)) V.Offer(FString::Printf(TEXT("lamp%d"),Model),
                FString(TEXT("Light the "))+Signs[Model-MoonLamp]+TEXT(" lantern"));
        }
        V.Hint=TEXT("A wrong lantern never loses your progress.");
    }
    else
    {
        V.Text=TEXT("Gather a fresh log and a piece of scrap metal. Keep your materials. Tom only needs the offcuts.");
        V.Hint=FString::Printf(TEXT("Wood shaving   %s      Metal curl   %s"),Score&1?TEXT("Yes"):TEXT("Find"),
                              Score&2?TEXT("Yes"):TEXT("Find"));
        if(Score!=3) V.Detail=TEXT("Look for fallen logs and small scrap piles by the Woodland path.");
        else
        {
            V.Detail=C.Route(EStation::Bench);
            if(C.At(EStation::Bench)) V.Offer(TEXT("fold"),TEXT("Fold the offcuts into a star"));
        }
    }
    if(C.At(EStation::Tent)) V.Offer(TEXT("away"),TEXT("Put this story away and keep my place"));
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    const int32 I=Number(Topic);
    if(!I || !Ready(C.Hero) || !C.Hero.FindComponentByClass<UEBMFestivalBox>())
        return TEXT("Finish your action and find the festival box.");
    FChange Tx(C.Hero);
    const int32 Was=Read(Tx,TEXT("active")),Score=Read(Tx,Keys[I]);
    auto Commit=[&](const TCHAR* Success){return Tx.Commit()?FString(Success):Tx.Reason();};
    if(Earned(Tx,I))
    {
        if(Was || !C.At(EStation::Tent)) return TEXT("Finish your story and come back to camp.");
        const bool Placed=Read(Tx,TEXT("show"))==I;
        if((Placed && Action==TEXT("hide")) || (!Placed && Action==TEXT("show")))
        {
            Tx.Set(Domain,TEXT("show"),Placed?0:I);
            return Commit(Placed?TEXT("Packed away."):TEXT("Resume to see your decoration."));
        }
        return TEXT("You already have this stamp.");
    }
    if(Action==TEXT("open") && Was!=I && C.At(EStation::Tent))
    {
        Tx.Set(Domain,TEXT("active"),I);
        return Commit(TEXT("Your story is open. Resume to explore."));
    }
    if(Was!=I) return TEXT("Open this story beside the tent first.");
    if(Action==TEXT("away") && C.At(EStation::Tent))
    {
        Tx.Set(Domain,TEXT("active"),0);
        return Commit(TEXT("Your place is kept in this adventure."));
    }
    if(Action==TEXT("finish") && Score==End[I] && (I==3?Near(C.Hero,LittleFir):C.At(EStation::Tent)))
    {
        Tx.Set(Domain,TEXT("active"),0);
        Tx.Set(Domain,TEXT("won"),Read(Tx,TEXT("won"))|(1<<(I-1)));
        Tx.Set(Domain,TEXT("show"),I);
        Tx.Pay(EBMFeast::Pay);
        Tx.Emit(TEXT("Mission"),Titles[I]);
        return Commit(TEXT("You earned \u00a310 and a decoration. Save your adventure to keep them."));
    }
    if(I==1)
    {
        for(int32 J=0;J<3;++J)
            if(!(Score&(1<<J)) && Action==FString::Printf(TEXT("egg%d"),J) && Near(C.Hero,J))
            {
                Tx.Set(Domain,Keys[I],Score|(1<<J));
                return Commit(TEXT("One more painted egg in the basket."));
            }
    }
    else if(I==2 && Score<3)
    {
        for(int32 J=Score;J<3;++J)
        {
            const int32 Model=Lanterns[J];
            if(Action==FString::Printf(TEXT("lamp%d"),Model) && Near(C.Hero,Model))
            {
                if(J!=Score) return FString(TEXT("This light can wait. Find the "))+Signs[Lanterns[Score]-MoonLamp]+TEXT(" next.");
                Tx.Set(Domain,Keys[I],Score+1);
                return Commit(TEXT("A light for the ferry!"));
            }
        }
    }
    else if(I==3 && Action==TEXT("fold") && Score==3 && C.At(EStation::Bench))
    {
        Tx.Set(Domain,Keys[I],7);
        return Commit(TEXT("Your star is ready for the tree."));
    }
    return TEXT("Stand beside the right decoration and try again.");
}

static FRegistration Policy({Domain,1,&Check,nullptr,&Gather});
static FRegister Chapter({Domain,TEXT("Woodland   /   The festival box"),109,&Show,&Use});
}
#endif

