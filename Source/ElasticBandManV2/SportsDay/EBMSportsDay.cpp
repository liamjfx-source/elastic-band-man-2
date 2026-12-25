#include "EBMSportsDay.h"
// The public archive keeps native Journey and game hosts as patches.
// Only the complete candidate owns Sports Day registration and dispatch.
#if __has_include("../Journey/EBMJourney.h") && __has_include("../CopperMX/EBMCopperMX.h") && __has_include("../MeadowGolf/EBMMeadowGolf.h")
#include "../EBMWorld.h"
#include "../Journey/EBMJourney.h"
#include "../Storybook/EBMStorybook.h"
#include "../VillageJoin/EBMShelves.h"
#include "../InlineSkates/EBMSkateClub.h"
#include "../HopStick/EBMHopRide.h"
#include "../RideClub/EBMStreetRide.h"
#include "../MeadowGolf/EBMMeadowRound.h"
#include "../CopperMX/EBMCopperMeet.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMSportsDay
{
using EBMBook::FContext;
using EBMBook::FView;
namespace Club
{
struct FGame {const TCHAR* Key;const TCHAR* Name;};
constexpr FGame Events[]={
    {EBMSkate::Club,TEXT("Wheel Club   /   Inline skates")},
    {EBMHop::Page,TEXT("Hop Club   /   Pogo stick")},
    {EBMStreetRide::Page,TEXT("Ride Club   /   Bikes and boards")},
    {EBMMeadow::Page,TEXT("Meadow Golf   /   Three flags")},
    {EBMCopper::Page,TEXT("Copper MX   /   Dirt bike")}
};
enum : int32 { Wheels, Hop, Street, Golf, Copper, Count };
static_assert(UE_ARRAY_COUNT(Events)==Count);

// Read the five existing records. Opening the book never pays or creates
// a page in a profile, even if a course is currently streamed out.
struct FBook
{
    int32 Skate=0,Land=0,Bends=0,Holes=0;
    int64 Lap=0;
    explicit FBook(const UEBMJourney& G)
    {
        Skate=int32(G.Get(EBMSkate::Club,TEXT("metres")));
        Land=int32(G.Get(EBMHop::Page,TEXT("landings")));
        for(int32 I=0;I<EBMStreetRide::Count;++I)
            Bends+=int32(G.Get(EBMStreetRide::Page,EBMStreetRide::Gates(I)));
        for(int32 I=0;I<3;++I)Holes+=int32(G.Get(EBMMeadow::Page,EBMMeadow::Best(I))>0);
        Lap=G.Get(EBMCopper::Page,TEXT("best"));
    }
    bool Started() const {return Skate>0 || Land>0 || Bends>0 || Holes>0 || Lap>0;}
    bool Won(int32 I) const
    {
        switch(I)
        {
        case Wheels:return Skate>=100;
        case Hop:return Land>=3;
        case Street:return Bends>0;
        case Golf:return Holes>0;
        case Copper:return Lap>0;
        default:return false;
        }
    }
    FString Banner() const
    {
        int32 N=0;
        for(int32 I=0;I<Count;++I)N+=int32(Won(I));
        if(N==Count)return TEXT("Five-star all-rounder");
        if(N>=3)return FString::Printf(TEXT("Sports Day champion   /   %d stars"),N);
        return FString::Printf(TEXT("%d of 3 stars for Sports Day champion"),N);
    }
    FString Results() const
    {
        const FString Dirt=Lap>0?FString::Printf(TEXT("%.2f s"),double(Lap)/1000.):FString(TEXT("0/1 lap"));
        return FString::Printf(TEXT("Skate %d m   Hops %d   Turn pairs %d\nGolf %d/3 holes   Copper MX %s"),
            Skate,Land,Bends,Holes,*Dirt);
    }
};

static int32 Equipped(AEBMCharacter& H)
{
    const auto* G=UEBMJourney::Find(H);
    if(!G)return INDEX_NONE;
    // A saved pair can be packed from the desk even without its art.
    if(G->Get(EBMSkate::Club,TEXT("wear"))==1)return Wheels;
    if(UEBMHopStick::Chosen(H))return Hop;
    if(UEBMRideClub::Chosen(H)!=INDEX_NONE)return Street;
    if(auto* A=AEBMCopperMX::Find(H);A && A->Event() && A->Event()->Same(H))return Copper;
    return INDEX_NONE;
}

static bool ShotUnderway(AEBMCharacter& H)
{
    auto* Site=AEBMMeadowGolf::Find(H);
    const auto* R=Site?Site->Card(H):nullptr;
    if(!R)return false;
    using E=EBMMeadow::EPlay;
    return R->Stage==E::Meter || R->Stage==E::Swing || R->Stage==E::Rolling ||
           R->Stage==E::Flight || R->StruckAt>=0. || (R->Stage==E::Holed && !R->bScored);
}

static AEBMCharacter* Rider(ACharacter* Actor)
{
    if(!IsInGameThread() || !IsValid(Actor))return nullptr;
    auto* H=Cast<AEBMCharacter>(Actor);
    if(!H || !H->HasAuthority() || H->GetNetMode()!=NM_Standalone ||
       !H->GetWorld() || H->GetWorld()->IsPaused() || H->bWaitingAfterWorldFall ||
       H->GetAttachParentActor() || H->IsHidden() || !H->GetActorEnableCollision() ||
       H->bCharging || H->bGrappling || H->Swing.Active() || H->ReachHand.Active() ||
       H->RoofPhase!=AEBMCharacter::ERoofPhase::None || H->IsPlayingRootMotion() ||
       !H->GetController() || H->GetController()->IsMoveInputIgnored() ||
       H->GetController()->IsLookInputIgnored())return nullptr;
    return H;
}
}

bool Enabled()
{
    static const bool Selected=FParse::Param(FCommandLine::Get(),TEXT("EBMSportsDay"));
    return Selected;
}
bool Member(const FString& Id)
{
    for(const auto& Sport:Club::Events)if(Id==Sport.Key)return true;
    return false;
}
bool Open(const FContext& C)
{
    if(!Enabled())return false;
    if(Club::Equipped(C.Hero)!=INDEX_NONE || Club::FBook(C.Session).Started())return true;
    for(const auto& Sport:Club::Events)
        if(EBMVillage::Available(C,Sport.Key))return true;
    return false;
}
bool OnFoot(AEBMCharacter& H)
{
    return Club::Equipped(H)==INDEX_NONE;
}
bool MayEquip(AEBMCharacter& H,const FString& Id)
{
    if(!Member(Id) || Id==EBMMeadow::Page || Club::ShotUnderway(H))return false;
    const int32 Owner=Club::Equipped(H);
    return Owner==INDEX_NONE || Id==Club::Events[Owner].Key;
}
bool Admit(const FContext& C,const FString& Id)
{
    if(!Enabled() || !Member(Id))return true;
    return Id==EBMMeadow::Page?OnFoot(C.Hero):MayEquip(C.Hero,Id);
}

// Select one provider before it can touch the integrator. A refused
// action falls back to ordinary CharacterMovement, never to another kit.
bool Roll(ACharacter* Actor,const FVector& Push,float& Cap,float& Friction,float& Brake)
{
    auto* H=Club::Rider(Actor);
    if(!H)return false;
    switch(Club::Equipped(*H))
    {
    case Club::Wheels:return UEBMInlineSkates::Glide(H,Push,Cap,Friction,Brake);
    case Club::Street:return UEBMRideClub::Coast(H,Push,Cap,Friction,Brake);
    case Club::Copper:return AEBMCopperMX::Drive(H,Push,Cap,Friction,Brake);
    default:return false;
    }
}
bool Lift(ACharacter* Actor,const FVector& Push,float DeltaTime,double& SpeedZ)
{
    auto* H=Club::Rider(Actor);
    if(!H)return false;
    switch(Club::Equipped(*H))
    {
    case Club::Hop:return UEBMHopStick::Spring(H,Push,DeltaTime,SpeedZ);
    case Club::Copper:return AEBMCopperMX::Ramp(H,Push,DeltaTime,SpeedZ);
    default:return false;
    }
}
void Capture(USkeletalMeshComponent* Body,bool bGrounded,bool bHands,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !IsValid(Body) || Out.Active)return;
    auto* H=Club::Rider(Cast<ACharacter>(Body->GetOwner()));
    if(!H || Body!=H->GetMesh())return;
    Out=EBMCoilReach::FFrame{};
    switch(Club::Equipped(*H))
    {
    case Club::Wheels:UEBMInlineSkates::Capture(Body,bGrounded,Out);break;
    case Club::Hop:UEBMHopStick::Capture(Body,bHands,bGrounded,Out);break;
    case Club::Street:UEBMRideClub::Capture(Body,bGrounded && bHands,Out);break;
    case Club::Copper:AEBMCopperMX::Capture(Body,bHands,Out);break;
    case INDEX_NONE:AEBMMeadowGolf::Capture(Body,bGrounded && bHands,Out);break;
    default:break;
    }
}

static void Show(const FContext& C,const FString&,FView& V)
{
    const Club::FBook Card(C.Session);
    V.Tag=TEXT("Sports Day");
    V.Heading=Card.Banner();
    V.Detail=Card.Results();
    const int32 Current=Club::Equipped(C.Hero);
    V.Text=TEXT("Win a star for 100 m on skates, 3 pogo landings, a turn pair, one hole or one lap.");
    V.Hint=TEXT("Try a wide S on a board or bike for your turning star.");
    if(Club::ShotUnderway(C.Hero))
    {
        V.Text=TEXT("Finish your golf shot or record your score before changing sports.");
        V.Hint=TEXT("Choose Meadow Golf for your scorecard.");
    }
    else if(Current!=INDEX_NONE)
    {
        const bool Trial=Current==Club::Copper;
        V.Text=FString(TEXT("Active   /   "))+Club::Events[Current].Name;
        V.Hint=Trial?TEXT("Returning the loan bike ends this attempt."):TEXT("Pack your kit to switch sports.");
        V.Offer(FString::Printf(TEXT("pack%d"),Current),Trial?TEXT("Return the loan bike"):TEXT("Pack my kit"),Trial);
    }
    for(int32 I=0;I<Club::Count;++I)
    {
        const auto& Event=Club::Events[I];
        if(Admit(C,Event.Key) && EBMVillage::Available(C,Event.Key))
            V.Link(Event.Key,Card.Won(I)?FString(TEXT("Won   /   "))+Event.Name:FString(Event.Name));
    }
    if(V.Choices.IsEmpty())V.Hint=TEXT("Your records are safe. The clubs are closed here.");
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    auto& H=C.Hero;
    const int32 Kit=Club::Equipped(H);
    if(!Enabled() || !Topic.IsEmpty() || Kit==INDEX_NONE || !EBMBook::Ready(H) ||
       UEBMJourney::Find(H)!=&C.Session || Action!=FString::Printf(TEXT("pack%d"),Kit) ||
       Club::ShotUnderway(H))return TEXT("Check your kit again when you are standing still.");
    bool Packed=false;
    switch(Kit)
    {
    case Club::Wheels:
    {
        EBMJourney::FChange T(H);
        if(!T.Ready() || T.Get(EBMSkate::Club,TEXT("wear"))!=1 ||
           T.Items(EBMSkate::Pair)!=1)return TEXT("Check your skates first.");
        if(!T.Set(EBMSkate::Club,TEXT("wear"),0) || !T.Commit())return T.Reason();
        Packed=true;
        break;
    }
    case Club::Hop:Packed=UEBMHopStick::Select(H,false);break;
    case Club::Street:Packed=UEBMRideClub::Select(H,INDEX_NONE);break;
    case Club::Copper:
        if(auto* Track=AEBMCopperMX::Find(H))Packed=Track->Return(H);
        break;
    default:break;
    }
    return Packed?TEXT("Ready to walk or try a new sport."):TEXT("Keep still and try again.");
}

static EBMBook::FRegister SportsSection({Desk,TEXT("Sports Day   /   Clubs and scorecard"),136,&Show,&Use});
}
#endif
