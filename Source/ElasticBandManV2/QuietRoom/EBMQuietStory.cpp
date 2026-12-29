#include "EBMQuietChamber.h"
#include "Engine/World.h"

namespace EBMQuiet
{
namespace Story
{
using namespace EBMBook;
using namespace EBMJourney;

static bool Validate(const FEBMProgressPage& P,const FInventory&)
{
    const int64 Read=P.Read(TEXT("record")),End=P.Read(TEXT("end"));
    return P.Read(TEXT("open"))==1 && (Read==0 || Read==1) && End>=0 && End<=2 &&
        (!End || Read==1) && P.Values.Num()==1+int32(Read!=0)+int32(End!=0);
}

constexpr const TCHAR* Key[]={TEXT("wheel"),TEXT("pulse"),TEXT("till")};
constexpr const TCHAR* Dial[]={TEXT("Wheel"),TEXT("Heart"),TEXT("Bell")};

static FString Clue(const UEBMJourney& Run,const FRoom& Booth)
{
    if(Booth.Tries>=2) return TEXT("Set Wheel to 2, Heart to 1 and Bell to 3. Then try the lock.");
    FString Line;
    for(int32 I=0;I<3;++I)
    {
        if(I) Line+=TEXT("    ");
        Line+=Dial[I];
        if(Run.Get(TEXT("letter"),Key[I]) || Booth.Tries==1)
            Line+=FString::Printf(TEXT(" %d"),Answer[I]);
        else Line+=I==0?TEXT(" tap tap"):I==1?TEXT(" thump"):TEXT(" ting ting ting");
    }
    return Line;
}
static FString Distance(const FContext& C,const FRoom& Room)
{
    const FVector D=Room.Site.Frame.GetLocation()-C.Hero.GetActorLocation();
    if(FMath::Abs(D.Z+90.)>380.)
        return TEXT("Take the lift to the Restricted B1 Laboratory. Find 02 Research between the two red doors.");
    if(D.Size2D()<175.) return TEXT("Stand still in front of the three brass dials. Finish any fight first.");
    const auto Yaw=FMath::UnwindDegrees(D.Rotation().Yaw-C.Hero.GetActorRotation().Yaw);
    return FString::Printf(TEXT("In 02 Research   /   %.0f m %s. Look for the ring of light."),
        D.Size2D()*.01,FMath::Abs(Yaw)>130.?TEXT("behind you"):Yaw< -35.?TEXT("left"):Yaw>35.?TEXT("right"):TEXT("ahead"));
}

static void Show(const FContext& C,const FString&,FView& V)
{
    const auto& Run=C.Session;
    const int64 End=Run.Get(Page,TEXT("end"));
    const bool Named=Run.Get(TEXT("swallows"),TEXT("end"))>0;
    V.Tag=TEXT("PLATFORM ZERO   /   B1");
    if(End)
    {
        V.Heading=End==1?TEXT("A knock at the tent"):TEXT("The sound of an open door");
        V.Text=End==1?TEXT("Two taps on the tent pole. One little heartbeat. Three bells. Someone outside is laughing. You tap back."):
            TEXT("At closing time the mill plays the tape. Children all down the river hold doors open for each other.");
        V.Hint=Named?TEXT("A note arrives from Finch. \"Thank you for remembering my name.\""):
            TEXT("Someone has signed a note with a feather. Look for a stamp at the tent.");
        V.Detail=TEXT("The tape is safe. You earned \u00a322.");
        return;
    }
    if(Run.Get(Page,TEXT("record")))
    {
        V.Heading=TEXT("The first escape");
        V.Text=TEXT("\"You could have squeezed under the door alone. Instead you stretched both arms and held it open for me. That's how we got out.\"");
        V.Hint=Named?TEXT("Finch drew two tiny hands under the words. Choose where the tape belongs."):
            TEXT("A paper feather is tucked under the spool. Choose where the tape belongs.");
        V.Detail=TEXT("Keep it at the tent or play it by the mill. Either ending earns \u00a322.");
        if(C.At(EStation::Tent)) V.Offer(TEXT("tent"),TEXT("Keep the tape for two friends"),true);
        else V.Link(TEXT("tent"),TEXT("Find the tent"));
        if(C.At(EStation::Mill)) V.Offer(TEXT("mill"),TEXT("Let the mill play the tape"),true);
        else V.Link(TEXT("mill"),TEXT("Find the mill"));
        return;
    }
    const auto* Room=UEBMQuietRoom::For(C.Hero);
    if(!Room)
    {
        V.Heading=TEXT("The booth is quiet");
        V.Text=TEXT("The B1 recording booth is unavailable here. A saved key stays in your book.");
        return;
    }
    if(Run.Get(Page,TEXT("open")))
    {
        V.Heading=TEXT("A machine with two reels");
        V.Text=TEXT("A paper bird has its beak caught in a tape. The label says FIRST ESCAPE.");
        if(Room->Inside(C.Hero))
        {
            V.Hint=TEXT("There is a little wind-up button under the bird.");
            V.Offer(TEXT("play"),TEXT("Play the tape and free the bird"));
        }
        else
        {
            V.Hint=Room->Lift<1.?TEXT("Close the book to let the shutter rise."):
                TEXT("Walk into the booth. Stand still in front of the two reels.");
            if(FVector::DistSquared(Room->Site.Frame.GetLocation(),C.Hero.GetActorLocation())>480.*480.)
                V.Detail=Distance(C,*Room);
        }
        return;
    }
    if(!Room->Front(C.Hero))
    {
        V.Heading=TEXT("The wall that listens");
        V.Text=Named?TEXT("Finch sent a little map of a room in the lab. \"It remembers the day we got away.\""):
            TEXT("Someone drew a wheel, a heart and a bell in the margin of an old lab map. The wall is waiting for an answer.");
        V.Hint=Distance(C,*Room);
        V.Detail=TEXT("B1 has guards. Come back whenever you like. You can work out the sounds in the room.");
        return;
    }
    V.Heading=TEXT("How many sounds?");
    V.Text=TEXT("Count each sound. Turn the dials until their numbers match. A dial goes back to one after three.");
    V.Hint=Clue(Run,*Room);
    V.Detail=Room->Tries?TEXT("The door will wait. You can try as often as you like."):TEXT("No timer. The sounds are from the Woodland letter.");
    for(int32 I=0;I<3;++I)
    {
        const int32 N=Room->Count[I];
        V.Offer(Key[I],FString::Printf(TEXT("%s    %d   /   Turn to %d"),Dial[I],N,N%3+1));
    }
    V.Offer(TEXT("check"),TEXT("Try the lock"));
}
static void ReadPage(const FContext& C,const FString& Topic,FView& V)
{
    Show(C,Topic,V);
    if(C.Session.Get(Page,TEXT("record")) && !C.Session.Get(Page,TEXT("end")))
    {
        if(Topic==TEXT("tent")) V.Hint=C.Route(EStation::Tent);
        else if(Topic==TEXT("mill")) V.Hint=C.Route(EStation::Mill);
    }
}
static FString Use(const FContext& C,const FString&,const FString& Action)
{
    if(!UEBMQuietRoom::Listed(C.Hero) || !EBMBook::Ready(C.Hero))
        return TEXT("Stand still and try again.");
    FChange Edit(C.Hero);
    if(Edit.Get(Page,TEXT("end"))) return TEXT("The tape already has a home.");
    if(Edit.Get(Page,TEXT("record")))
    {
        const bool bAtTent=Action==TEXT("tent") && C.At(EStation::Tent);
        const bool bAtMill=Action==TEXT("mill") && C.At(EStation::Mill);
        if(!bAtTent && !bAtMill) return TEXT("Bring the tape to the tent or mill.");
        Edit.Set(Page,TEXT("end"),bAtTent?1:2);
        Edit.Pay(22);
        Edit.Emit(TEXT("Mission"),TEXT("Platform Zero"));
        return Edit.Commit()?FString(TEXT("The tape is safe. You earned \u00a322. Save to keep your choice.")):Edit.Reason();
    }
    auto* R=UEBMQuietRoom::For(C.Hero);
    if(!R) return TEXT("The booth is unavailable here.");
    if(Edit.Get(Page,TEXT("open")))
    {
        if(Action!=TEXT("play") || !R->Inside(C.Hero)) return TEXT("Stand by the two reels inside the booth.");
        Edit.Claim(Page,TEXT("record"));
        return Edit.Commit()?FString(TEXT("The bird slips free. A small voice starts to speak.")):Edit.Reason();
    }
    if(!R->Front(C.Hero)) return TEXT("Stand by the dials in Research.");
    for(int32 I=0;I<3;++I) if(Action==Key[I])
    {
        R->Count[I]=R->Count[I]%3+1;
        R->Paint(C.Hero.GetWorld()->GetTimeSeconds(),false);
        return FString::Printf(TEXT("%s   %d"),Dial[I],R->Count[I]);
    }
    if(Action!=TEXT("check")) return TEXT("Choose a dial.");
    for(int32 I=0;I<3;++I) if(R->Count[I]!=Answer[I])
    {
        R->Tries=FMath::Min(2,R->Tries+1);
        return FString::Printf(TEXT("Try the %s again. Look at the hint."),Dial[I]);
    }
    Edit.Claim(Page,TEXT("open"));
    return Edit.Commit()?FString(TEXT("Click! Close the book and walk into the booth.")):Edit.Reason();
}

static EBMJourney::FRegistration QuietRule({Page,1,&Validate,nullptr,nullptr});
static EBMBook::FRegister QuietChapter({Page,TEXT("Platform Zero"),12,&ReadPage,&Use});
}
}

