#if __has_include("../Storybook/EBMStorybook.h") && __has_include("../Journey/EBMJourney.h") && __has_include("../Workshop/EBMOpeningHours.h")
#include "EBMShiftTable.h"
#include "EBMNeighbours.h"
#include "../EBMWorld.h"
#include "Engine/World.h"

namespace EBMNeighbours
{
namespace FerryLight
{
bool Valid(const FEBMProgressPage& P,const FInventory&)
{
    int32 Fields=0,Friends=0;
    auto Read=[&](const FString& K)
    {
        const int64 Value=P.Read(K);
        if(Value) ++Fields;
        return Value;
    };
    for(int32 I=0;I<Count;++I)
    {
        const int64 Start=Read(Field(I,TEXT("start")));
        const int64 Goal=Read(Field(I,TEXT("goal")));
        const int64 Done=Read(Field(I,TEXT("done")));
        if(Start>1 || Done>1 || Goal>People[I].Goal || (Goal && !Start) ||
           (Done && Goal!=People[I].Goal)) return false;
        if(Done) ++Friends;
    }
    const int64 Glow=Read(TEXT("lantern"));
    return Fields==P.Values.Num() && Glow<=2 && (!Glow || Friends==Count);
}

// These facts are emitted after a real gathering or bench action has been
// accepted. The original action and the matching objective publish together.
void Listen(FChange& Change,const FFact& F)
{
    int32 I=INDEX_NONE;
    int64 Add=F.Count;
    if(F.Verb==TEXT("Gather") && F.Subject==TEXT("Stone")) I=0;
    if(F.Verb==TEXT("Find") && F.Subject==TEXT("Glass")) {I=0;Add=3;}
    if(F.Verb==TEXT("Craft") && F.Subject==TEXT("Metal")) I=1;
    if(I<0 || !Change.Get(Page,Field(I,TEXT("start"))) || Change.Get(Page,Field(I,TEXT("done")))) return;
    const FString Key=Field(I,TEXT("goal"));
    Change.Set(Page,Key,FMath::Min<int64>(People[I].Goal,Change.Get(Page,Key)+Add));
}

int32 Index(const FString& Topic)
{
    for(int32 I=0;I<Count;++I) if(Topic==People[I].Id) return I;
    return INDEX_NONE;
}
int32 Friends(const UEBMJourney& Run)
{
    int32 Total=0;
    for(int32 I=0;I<Count;++I) if(Run.Get(Page,Field(I,TEXT("done")))) ++Total;
    return Total;
}
bool Talking(const FContext& C,int32 I)
{
    auto* Service=C.Hero.FindComponentByClass<UEBMNeighbours>();
    auto* Person=Service?Service->Person(I):nullptr;
    return IsValid(Person) && !Person->IsHidden() && Beside(C.Hero,*Person,340.);
}
FString Where(const FContext& C,int32 I,const EBMLocalTime::FReading& Time)
{
    if(!Time.bAvailable) return TEXT("The village clock is unavailable here.");
    const EStation Place=Station(I,Time);
    if(Place!=EStation::None)
    {
        if(Talking(C,I)) return FString(TEXT("Talking to "))+People[I].Name+TEXT(" at ")+Location(Place)+TEXT(".");
        if(C.At(Place))
        {
            const auto* Service=C.Hero.FindComponentByClass<UEBMNeighbours>();
            if(!Service || !Service->Person(I)) return TEXT("No safe meeting spot here yet. Try another stop or shift.");
            return FString(TEXT("Stand close to "))+People[I].Name+TEXT(" with a clear view.");
        }
        return C.Route(Place);
    }
    int32 Wait=1441;
    const FShift* Next=nullptr;
    for(const auto& Shift:People[I].Hours)
    {
        const int32 N=(Shift.From+1440-Time.Minutes)%1440;
        if(N<Wait){Wait=N;Next=&Shift;}
    }
    return Next?FString::Printf(TEXT("Resting. Back at %s at %02d:%02d."),Location(Next->Place),
                                Next->From/60,Next->From%60):FString();
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    if(!C.Hero.FindComponentByClass<UEBMNeighbours>())
    {
        V.Heading=TEXT("Woodland neighbours");
        V.Text=TEXT("These rounds are unavailable here. Any saved help stays in your book.");
        return;
    }
    const auto& Run=C.Session;
    const auto Time=EBMLocalTime::Read(C.Hero.GetWorld());
    if(Topic==TEXT("hours"))
    {
        V.Tag=TEXT("WOODLAND   /   ")+Time.Face();
        V.Heading=TEXT("Today's rounds");
        V.Text=TEXT("Nell    06-12 bench, 12-18 shop, 18-23 tent.\nTom    07-12 mill, 12-17 bench, 17-21 mill.");
        V.Hint=TEXT("Rui    18-07 clinic, 07-11 tent.");
        V.Detail=TEXT("The rounds repeat every day. Come back any time.");
        return;
    }
    const int32 I=Index(Topic);
    const int32 Glow=int32(Run.Get(Page,TEXT("lantern")));
    V.Tag=TEXT("WOODLAND   /   ")+Time.Face();
    if(I<0)
    {
        V.Heading=TEXT("The ferry light");
        V.Text=Glow==1?TEXT("A honey light shines by your tent after sunset. The children call it the little sun."):
               Glow==2?TEXT("Your blue light glows like the old river crossing. Rui has added a star beside it on the map."):
               TEXT("A lamp needs a window, a hook and a flame. Meet the neighbours in any order. They remember you between shifts.");
        const int32 Done=Friends(Run);
        V.Hint=FString::Printf(TEXT("Friends who helped   %d / %d"),Done,Count);
        for(int32 K=0;K<Count;++K)
        {
            const auto Place=Station(K,Time);
            V.Link(People[K].Id,FString(People[K].Name)+TEXT("   /   ")+
                    (!Time.bAvailable?TEXT("Clock unavailable"):Place==EStation::None?TEXT("Off duty"):Location(Place)));
        }
        if(Done==Count && !Glow)
        {
            V.Detail=C.Route(EStation::Tent);
            if(C.At(EStation::Tent))
            {
                V.Offer(TEXT("sun"),TEXT("Hang a honey lamp at the tent"),true);
                V.Offer(TEXT("river"),TEXT("Hang a river blue lamp at the tent"),true);
            }
        }
        else if(Glow) V.Detail=Run.Get(TEXT("letter"),TEXT("end"))?
            TEXT("Someone has tucked a folded paper bird beside the lamp."):TEXT("Look under your pillow for a letter.");
        else V.Detail=TEXT("Choose a name for directions. Talk to them when you are nearby.");
        V.Link(TEXT("hours"),TEXT("View all shifts"));
        return;
    }
    const auto& R=People[I];
    V.Heading=FString(R.Name)+TEXT("   /   ")+R.Role;
    V.Detail=Where(C,I,Time);
    const bool Near=Talking(C,I);
    const int32 Goal=int32(Run.Get(Page,Field(I,TEXT("goal"))));
    if(Run.Get(Page,Field(I,TEXT("done"))))
    {
        V.Text=R.Thanks;
        V.Hint=Glow?TEXT("The new lamp is up. Visit after sunset."):TEXT("Your friend has helped with the lamp.");
        return;
    }
    if(!Run.Get(Page,Field(I,TEXT("start"))))
    {
        V.Text=Near?R.Hello:TEXT("Meet me on my rounds. I have a piece of the old ferry lamp.");
        V.Hint=FString::Printf(TEXT("Helping earns \u00a3%d. There is no time limit."),R.Pay);
        if(Near) V.Offer(TEXT("help"),TEXT("I can help"));
        return;
    }
    if(Goal==R.Goal)
    {
        V.Text=TEXT("Ready! Go back and show your friend.");
        V.Hint=FString::Printf(TEXT("Thank-you gift   \u00a3%d"),R.Pay);
        if(Near) V.Offer(TEXT("finish"),TEXT("Show what I did"));
        return;
    }
    V.Text=R.Help;
    if(I==2)
    {
        V.Hint=FString::Printf(TEXT("Clinic %s     Tent %s"),Goal&1?TEXT("marked"):TEXT("needed"),Goal&2?TEXT("marked"):TEXT("needed"));
        if(!(Goal&1) && C.At(EStation::Clinic)) V.Offer(TEXT("clinic"),TEXT("Mark the view at the clinic"));
        if(!(Goal&2) && C.At(EStation::Tent)) V.Offer(TEXT("camp"),TEXT("Mark the view at the tent"));
        V.Detail=C.Route(Goal&1?EStation::Tent:EStation::Clinic);
    }
    else
    {
        V.Hint=FString::Printf(TEXT("Since you agreed   %d / %d"),Goal,R.Goal);
        if(I==1) V.Detail=C.Route(EStation::Bench);
    }
}
FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    if(!Ready(C.Hero) || !C.Hero.FindComponentByClass<UEBMNeighbours>()) return TEXT("Stand still to talk.");
    FChange T(C.Hero);
    const int32 I=Index(Topic);
    if(I<0)
    {
        if(!Topic.IsEmpty() || (Action!=TEXT("sun") && Action!=TEXT("river")) ||
           Friends(C.Session)!=Count || T.Get(Page,TEXT("lantern")) || !C.At(EStation::Tent))
            return TEXT("Visit the tent when you have all three parts.");
        T.Set(Page,TEXT("lantern"),Action==TEXT("sun")?1:2);
        T.Emit(TEXT("Mission"),TEXT("Ferry light"));
        return T.Commit()?FString(TEXT("Your lamp will light up at dusk.")):T.Reason();
    }
    const FString Start=Field(I,TEXT("start")),Goal=Field(I,TEXT("goal")),Done=Field(I,TEXT("done"));
    if(T.Get(Page,Done)) return TEXT("You've already helped.");
    if(I==2 && (Action==TEXT("clinic") || Action==TEXT("camp")))
    {
        const int32 Bit=Action==TEXT("clinic")?1:2;
        if(!T.Get(Page,Start) || (T.Get(Page,Goal)&Bit) || !C.At(Bit==1?EStation::Clinic:EStation::Tent))
            return TEXT("Stand at the unmarked end of the path.");
        T.Set(Page,Goal,T.Get(Page,Goal)|Bit);
        return T.Commit()?FString(TEXT("You marked the path on Rui's map.")):T.Reason();
    }
    if(!Talking(C,I)) return TEXT("Check today's rounds and stand close to your friend.");
    if(Action==TEXT("help"))
    {
        T.Claim(Page,Start);
        return T.Commit()?FString(People[I].Help):T.Reason();
    }
    if(Action!=TEXT("finish") || !T.Get(Page,Start) || T.Get(Page,Goal)!=People[I].Goal)
        return TEXT("Check the request again.");
    T.Claim(Page,Done);
    T.Pay(People[I].Pay);
    T.Emit(TEXT("Neighbour"),People[I].Id);
    return T.Commit()?FString(People[I].Thanks):T.Reason();
}
static FRegistration Rule({Page,1,&Valid,nullptr,&Listen});
static FRegister Chapter({TEXT("friends"),TEXT("Neighbours and the ferry light"),70,&Show,&Use});
}
}
#endif

