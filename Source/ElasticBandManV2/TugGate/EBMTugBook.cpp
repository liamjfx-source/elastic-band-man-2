#include "EBMTugCourse.h"

namespace EBMTug
{
static bool CheckRibbon(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    return P.Values.Num()==1 && P.Read(Badge)==1;
}

static EBMJourney::FRegistration RibbonRule({Page,1,CheckRibbon});
static void Guide(const EBMBook::FContext& C,const FString&,EBMBook::FView& V)
{
    auto& H=C.Hero;
    const bool Pin=C.Session.Get(Page,Badge)==1;
    V.Tag=TEXT("CAMP SCHOOL");
    V.Heading=TEXT("Pull and roll");
    V.Detail=Pin?TEXT("Spring Ribbon earned"):TEXT("First crossing wins a Spring Ribbon.");
    auto* Gate=UEBMTugGate::Find(H);
    if(!Gate || !C.Session.Writable())
    {
        V.Text=TEXT("Practise in a local adventure with the camp kit.");
        return;
    }
    if(Gate->Placed(H))
    {
        const bool Go=Gate->Raised(H);
        V.Text=Go?TEXT("Walk straight through the arrows. Keep going until you stand up."):
            TEXT("Face the ring from three big steps away. Tap it or aim and use it. Stay still while you pull.");
        V.Hint=Go?TEXT("Both ends stay open. You can turn back."):TEXT("Pull first. Roll when the arrows light up.");
        V.Offer(TEXT("pack"),TEXT("Pack away the gate"));
    }
    else
    {
        V.Text=TEXT("Put up a practice gate on flat grass near your tent. Face an open space.");
        V.Hint=EBMTug::NearTent(H)?TEXT("Leave ten big steps in front of you."):C.Route(EBMBook::EStation::Tent);
        if(EBMTug::NearTent(H)) V.Offer(TEXT("place"),TEXT("Put up the practice gate"));
    }
}
static FString Act(const EBMBook::FContext& C,const FString& Topic,const FString& Id)
{
    auto* Gate=UEBMTugGate::Find(C.Hero);
    if(Gate && Topic.IsEmpty())
    {
        if(Id==TEXT("place")) return Gate->Place(C.Hero);
        if(Id==TEXT("pack")) return Gate->Pack(C.Hero);
    }
    return TEXT("Open the camp lesson again.");
}
static EBMBook::FRegister Chapter({Page,TEXT("Pull and roll"),8,Guide,Act});
}

