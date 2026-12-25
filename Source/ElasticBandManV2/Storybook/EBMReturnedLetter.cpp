#if __has_include("../Journey/EBMJourney.h")
#include "EBMStorybook.h"
#include "../EBMWorld.h"
#include "../EBMAdventureRules.h"

// The returned letter. The three clues are independent and every action is
// performed at its live station. No tutorial bit, synthetic tag or map point.
namespace EBMBook::Letter
{
constexpr const TCHAR* Page=TEXT("letter");
struct FClue
{
    EStation Place;
    const TCHAR* Id;
    const TCHAR* Action;
    const TCHAR* Found;
};
constexpr FClue Clues[]={
    {EStation::Mill,TEXT("wheel"),TEXT("Turn the mill wheel"),TEXT("The wheel knocks twice. A paper feather slips out.")},
    {EStation::Clinic,TEXT("pulse"),TEXT("Press the little red heart"),TEXT("One pulse. The heart opens to show a paper wing.")},
    {EStation::Shop,TEXT("till"),TEXT("Try the old till bell"),TEXT("Three rings. Under the bell is a paper beak.")}
};

bool Check(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    if(P.Read(TEXT("open"))!=1) return false;
    const int64 Radio=P.Read(TEXT("radio")),Steps=P.Read(TEXT("steps")),End=P.Read(TEXT("end"));
    if(Radio>2 || Steps>3 || End>2 || (Steps && !Radio) || (End && Steps!=3)) return false;
    int32 Fields=1+(Radio!=0)+(Steps!=0)+(End!=0);
    for(const auto& Clue:Clues)
    {
        const int64 N=P.Read(Clue.Id);
        if(N>1 || (Radio && !N)) return false;
        Fields+=N!=0;
    }
    return Fields==P.Values.Num();
}

void Show(const FContext& C,const FString& Topic,FView& V)
{
    auto Read=[&](const TCHAR* Id){return C.Session.Get(Page,Id);};
    V.Tag=TEXT("WOODLAND   /   THE RETURNED LETTER");
    if(!Read(TEXT("open")))
    {
        V.Heading=TEXT("A bird under your pillow");
        V.Text=TEXT("Someone has folded a letter into a tiny bird. Your tent is drawn on its wing.");
        V.Hint=C.Route(EStation::Tent);
        if(C.At(EStation::Tent)) V.Offer(TEXT("open"),TEXT("Unfold the bird"));
        return;
    }
    if(const int64 End=Read(TEXT("end")))
    {
        V.Heading=End==1?TEXT("Letters to the editor"):TEXT("Post for a traveller");
        V.Text=End==1?TEXT("June printed your reply. Children are sending paper birds to the newspaper. Each one has a different name.")
                     :TEXT("There is a new reply in the tent. Someone drew two birds flying out of a letter box. The second one looks just like you.");
        V.Hint=C.Session.Get(TEXT("press"),TEXT("printed"))
            ? TEXT("You earned \u00a312. The whole town now knows your story.")
            : TEXT("You earned \u00a312. Look for June at the Evening Press when you reach Calderwick.");
        V.Detail=Read(TEXT("radio"))==2?TEXT("Your repaired radio still works."):TEXT("You returned the borrowed radio.");
        return;
    }
    int32 Found=0;
    const FClue* Next=nullptr;
    for(const auto& Clue:Clues)
    {
        if(Read(Clue.Id)){++Found;continue;}
        if(C.At(Clue.Place)) V.Offer(Clue.Id,Clue.Action);
        else V.Link(Clue.Id,FString::Printf(TEXT("Find %s"),Location(Clue.Place)));
        if(!Next || Topic==Clue.Id) Next=&Clue;
    }
    if(Next)
    {
        V.Heading=FString::Printf(TEXT("Three sounds   %d / 3"),Found);
        V.Text=TEXT("\"To the one who got out. Return to the lab.\" Someone added a note in pencil. \"Send a reply. Wheel, heart, bell. Count the sounds.\"");
        V.Hint=C.Route(Next->Place);
        V.Detail=FString::Printf(TEXT("Wheel %s     Heart %s     Bell %s"),Read(TEXT("wheel"))?TEXT("2"):TEXT("?"),
                                 Read(TEXT("pulse"))?TEXT("1"):TEXT("?"),Read(TEXT("till"))?TEXT("3"):TEXT("?"));
        return;
    }
    if(!Read(TEXT("radio")))
    {
        V.Heading=TEXT("Put the bird back together");
        V.Text=TEXT("The beak points to a radio on the workbench. Borrow one for free, or fix the old one to practise crafting.");
        if((C.Lessons & EBMAdventure::Bit(EBMAdventure::Lesson::Craft))!=0)
            V.Text=TEXT("You already made an axe. Can you fix a radio too? You can also borrow the village set for free.");
        V.Hint=C.Route(EStation::Bench);
        V.Detail=FString::Printf(TEXT("Your bag holds %d timber and %d scrap metal."),C.Hero.Inventory.FindRef(TEXT("Timber")),
                                 C.Hero.Inventory.FindRef(TEXT("Scrap metal")));
        if(C.At(EStation::Bench))
        {
            V.Offer(TEXT("borrow"),TEXT("Borrow a radio for free"),true);
            V.Offer(TEXT("repair"),TEXT("Fix it with 1 timber and 1 scrap metal"),true);
        }
        return;
    }
    const int32 Steps=int32(Read(TEXT("steps")));
    if(Steps<3)
    {
        V.Heading=TEXT("Tap the radio key");
        V.Text=TEXT("Send the sounds in order. The wheel knocked twice. The heart beat once. The bell rang three times.");
        V.Detail=FString::Printf(TEXT("%d of 3 sent. Try as often as you like."),Steps);
        V.Hint=C.Route(EStation::Bench);
        if(C.At(EStation::Bench))
        {
            V.Offer(TEXT("one"),TEXT("One tap"));
            V.Offer(TEXT("two"),TEXT("Two taps"));
            V.Offer(TEXT("three"),TEXT("Three taps"));
        }
        return;
    }
    V.Heading=TEXT("A voice on the radio");
    V.Text=TEXT("\"I'm June at the Evening Press. I saw you escape through the letter box. They still call you a specimen. What would you like to say?\"");
    V.Hint=C.Route(EStation::Tent);
    V.Detail=TEXT("Finish the reply at your tent. Either ending earns \u00a312.");
    if(C.At(EStation::Tent))
    {
        V.Offer(TEXT("send"),TEXT("Tell June to print my name"),true);
        V.Offer(TEXT("leave"),TEXT("Leave a map for the next escapee"),true);
    }
}

FString Use(const FContext& C,const FString&,const FString& Id)
{
    EBMJourney::FChange Change(C.Hero);
    auto Read=[&](const TCHAR* K){return Change.Get(Page,K);};
    auto Done=[&](const TCHAR* Line)->FString
    {
        Change.Emit(TEXT("Letter"),Id);
        return Change.Commit()?FString(Line):Change.Reason();
    };
    if(!Read(TEXT("open")) && Id==TEXT("open") && C.At(EStation::Tent))
    {
        Change.Claim(Page,Id);
        return Done(TEXT("The ink is fresh. Find the three sounds in any order."));
    }
    if(!Read(TEXT("open")) || Read(TEXT("end"))) return TEXT("That letter is closed.");
    bool bAll=true;
    for(const auto& Clue:Clues)
    {
        if(Read(Clue.Id)) continue;
        bAll=false;
        if(Id==Clue.Id && C.At(Clue.Place))
        {
            Change.Claim(Page,Id);
            return Done(Clue.Found);
        }
    }
    if(!bAll) return TEXT("Find the missing sounds first.");
    if(!Read(TEXT("radio")) && C.At(EStation::Bench) && (Id==TEXT("borrow") || Id==TEXT("repair")))
    {
        const bool Fix=Id==TEXT("repair");
        if(Fix)
        {
            Change.Use(TEXT("Timber"));
            Change.Use(TEXT("Scrap metal"));
            Change.Train(EEBMSkill::Crafting,18);
            Change.Emit(TEXT("Craft"),TEXT("Field radio"));
        }
        Change.Set(Page,TEXT("radio"),Fix?2:1);
        return Done(Fix?TEXT("The dial lights up. You practised crafting."):TEXT("The village radio is yours to use."));
    }
    const int32 N=int32(Read(TEXT("steps")));
    if(Read(TEXT("radio")) && N<3 && C.At(EStation::Bench))
    {
        const TCHAR* Keys[]={TEXT("two"),TEXT("one"),TEXT("three")};
        if(Id!=Keys[0] && Id!=Keys[1] && Id!=Keys[2]) return TEXT("Try the radio key.");
        if(Id!=Keys[N])
        {
            if(!N) return TEXT("Start with two taps for the wheel. Nothing spent.");
            Change.Set(Page,TEXT("steps"),0);
            return Done(TEXT("Static. Start again with the wheel. Nothing spent."));
        }
        Change.Set(Page,TEXT("steps"),N+1);
        return Done(N==2?TEXT("Someone answered. Go back to the tent."):N?TEXT("Now the bell."):TEXT("Now the heart."));
    }
    if(N==3 && (Id==TEXT("send") || Id==TEXT("leave")) && C.At(EStation::Tent))
    {
        Change.Set(Page,TEXT("end"),Id==TEXT("send")?1:2);
        Change.Pay(12);
        Change.Emit(TEXT("Mission"),TEXT("Returned letter"));
        return Done(TEXT("Your reply is on its way. You earned \u00a312."));
    }
    return TEXT("Move closer to the place on the page.");
}

static EBMJourney::FRegistration Rule({Page,1,&Check,nullptr,nullptr});
static FRegister Chapter({Page,TEXT("The returned letter"),10,&Show,&Use});
}
#endif
