#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMRiverWork.h"
#include "Engine/World.h"

namespace EBMRiver
{
namespace Letter
{
using EBMBook::FContext;
using EBMBook::FView;
using EBMBook::EStation;

static bool Check(const FEBMProgressPage& P,const EBMJourney::FInventory&)
{
    if(P.Read(TEXT("open"))!=1) return false;
    const int64 Lab=P.Read(Keys[0]),Works=P.Read(Keys[1]),Found=P.Read(Keys[2]),End=P.Read(TEXT("end"));
    if(Lab>1 || Works>1 || Found>1 || End>2 || (Found && (!Lab || !Works)) || (End && !Found)) return false;
    return P.Values.Num()==1+int32(Lab)+int32(Works)+int32(Found)+(End?1:0);
}

// A known saved rescue remains readable if its scene is switched off.
static EBMJourney::FRegistration Register({Page,1,&Check,nullptr,nullptr});

static const FWork* Get(const FContext& C)
{
    auto* W=C.Hero.GetWorld();
    auto* River=W?W->GetSubsystem<UEBMRiverSignal>():nullptr;
    const auto* Work=River?River->Site():nullptr;
    return Work && Work->Current(C.Hero,C.Session)?Work:nullptr;
}

static FString Way(const AEBMCharacter& H,const FVector& To)
{
    const auto D=To-H.GetActorLocation();
    const auto Heading=FRotator::NormalizeAxis(D.Rotation().Yaw-H.GetActorRotation().Yaw);
    const TCHAR* Turn=FMath::Abs(Heading)<30.?TEXT("ahead"):FMath::Abs(Heading)>150.?TEXT("behind you"):
                      Heading<0.?TEXT("to your left"):TEXT("to your right");
    if(D.Size2D()<63. && FMath::Abs(D.Z)<131.) return TEXT("Stand still on the marker. Wait until nobody is chasing you.");
    return FString::Printf(TEXT("About %.0f m %s%s."),D.Size2D()*.01,Turn,
             D.Z>218.?TEXT(", higher up"):D.Z< -262.?TEXT(", below you"):TEXT(""));
}

static void Show(const FContext& C,const FString&,FView& V)
{
    V.Tag=TEXT("FLOODED WORKS   /   RESCUE");
    V.Heading=TEXT("Penny the tin fish");
    const auto* Work=Get(C);
    if(!Work){V.Text=TEXT("The pumping station is out of reach here.");return;}
    const auto& Run=C.Session;
    const auto& Site=Work->Place;
    if(!Run.Get(Page,TEXT("open")))
    {
        V.Text=TEXT("Tom made a little fish from an old biscuit tin. It used to carry messages across the mill pond. Its bell is ringing under the pumps.");
        V.Detail=TEXT("Two blue wheels can stop the leak. Turn them in either order. There is no time limit.");
        V.Hint=TEXT("Stay off red water. A filter collar and a storm wrap help protect your bands.");
        if(Run.Writable()) V.Offer(TEXT("start"),TEXT("Help Tom find Penny"));
        return;
    }
    const bool Lab=Run.Get(Page,Keys[0])!=0,Works=Run.Get(Page,Keys[1])!=0;
    const bool Found=Run.Get(Page,Keys[2])!=0;
    const int64 End=Run.Get(Page,TEXT("end"));
    if(End)
    {
        V.Text=End==1?
            TEXT("Penny swims between the old mill and the ferry again. Every morning the first message says, 'Good morning, Tom.'"):
            TEXT("Penny carries drawings from bed to bed in a little blue tank. Rui says even the night shift has started drawing.");
        V.Detail=TEXT("Both wheels are locked. The old red sump is safe in this adventure.");
        V.Hint=TEXT("Penny's story stays in the book.");
        return;
    }
    if(Found)
    {
        V.Text=TEXT("Inside Penny is a damp letter. 'Where should I carry messages next?' Choose the mill pond or the clinic. The decision is yours.");
        V.Detail=TEXT("The rescue added \u00a318 and two loose bundles. A shop can secure any you still carry.");
        V.Hint=C.Route(EStation::Mill)+TEXT("\n")+C.Route(EStation::Clinic);
        if(C.At(EStation::Mill)) V.Offer(TEXT("pond"),TEXT("Let Penny carry letters at the mill"),true);
        if(C.At(EStation::Clinic)) V.Offer(TEXT("ward"),TEXT("Give Penny to Rui's clinic"),true);
        return;
    }
    if(Lab && Works)
    {
        V.Text=TEXT("The last bubble has popped. Find the little silver fish on the turquoise cover in the pump station.");
        V.Detail=TEXT("Stand still over Penny to wind the key. Escape any guards first.");
        V.Hint=Way(C.Hero,Site.At[2]);
        return;
    }
    V.Text=FString::Printf(TEXT("B1 Research    %s\nFlooded Works    %s"),Lab?TEXT("Done"):TEXT("Waiting"),
                           Works?TEXT("Done"):TEXT("Waiting"));
    const bool DoLab=!Lab && (Works ||
        FVector::Dist2D(C.Hero.GetActorLocation(),Site.At[0])<FVector::Dist2D(C.Hero.GetActorLocation(),Site.At[1]));
    V.Detail=DoLab?TEXT("Use the lift in Central Research Lab. Stand still on the blue wheel in the middle B1 room."):
                   TEXT("At Flooded Works follow the main aisle. The blue wheel is on dry ground beside the red tank.");
    V.Hint=Way(C.Hero,Site.At[DoLab?0:1])+TEXT(" Step away from red water as soon as it warns you.");
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    if(!Topic.IsEmpty() || !Get(C) || !EBMBook::Ready(C.Hero)) return TEXT("Try again on foot.");
    EBMJourney::FChange T(C.Hero);
    if(Action==TEXT("start") && !T.Get(Page,TEXT("open")))
    {
        T.Claim(Page,TEXT("open"));
        if(!T.Commit()) return T.Reason();
        return TEXT("Find the two blue wheels. Stand still to turn each one.");
    }
    const bool Pond=Action==TEXT("pond") && C.At(EStation::Mill);
    const bool Ward=Action==TEXT("ward") && C.At(EStation::Clinic);
    if((!Pond && !Ward) || !T.Get(Page,Keys[2]) || T.Get(Page,TEXT("end")))
        return TEXT("Bring Penny to the mill or clinic first.");
    T.Set(Page,TEXT("end"),Pond?1:2);
    T.Emit(TEXT("Mission"),TEXT("Penny the tin fish"));
    if(!T.Commit()) return T.Reason();
    return TEXT("Penny has a new home. Save your adventure to remember it.");
}
}

TSharedPtr<EBMBook::FRegister> FWork::Chapter()
{
    return MakeShared<EBMBook::FRegister>(EBMBook::FSection{
        Page,TEXT("Penny the tin fish"),44,&Letter::Show,&Letter::Use});
}
}
#endif

