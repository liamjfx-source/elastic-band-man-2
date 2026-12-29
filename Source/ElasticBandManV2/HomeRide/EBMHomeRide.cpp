#include "EBMHomeRide.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../EBMProfileStore.h")
#define EBM_CAMP_RIDE 1
#include "EBMReturnStop.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#if __has_include("../HomeKeys/EBMListings.h")
#include "../HomeKeys/EBMListings.h"
#include "Components/BoxComponent.h"
#define EBM_HOME_RIDE 1
#endif
#endif

namespace EBMHomeRide
{
bool Enabled()
{
#if defined(EBM_CAMP_RIDE)
    return EBMJourney::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("EBMHomeRide"));
#else
    return false;
#endif
}

#if defined(EBM_CAMP_RIDE)
AActor* Start(AEBMCharacter& H)
{
    if(!H.GetWorld() || !EBMBook::Bound(H,EBMBook::EStation::Tent)) return nullptr;
    AActor* Found=nullptr;
    for(TActorIterator<APlayerStart> It(H.GetWorld());It;++It)
    {
        if(!It->ActorHasTag(TEXT("EBM_WOODLAND_013C")) ||
           !It->ActorHasTag(TEXT("EBM_ID=player.start"))) continue;
        if(Found) return nullptr;
        Found=*It;
    }
    return Found;
}

bool FStop::Allows(AEBMCharacter& H,const FVector& Centre,double Radius) const
{
    auto* Site=Marker.Get();
    if(!Site || Site->GetWorld()!=H.GetWorld() || !Site->GetActorTransform().Equals(Frame,.001) ||
       Centre.ContainsNaN() || !FMath::IsFinite(Radius) || Radius<=0.) return false;
    if(IsCamp()) return FVector::Dist(Centre,Frame.GetLocation())<=275. && Start(H)==Site;
#if defined(EBM_HOME_RIDE)
    auto* Run=UEBMJourney::Find(H);
    auto* House=Cast<AEBMHomeSite>(Site);
    if(!House || !Run || !EBMHomes::Owned(*Run,Key) || EBMHomes::Address(H.GetWorld(),Key)!=House ||
       !House->Interior || !House->Interior->GetComponentScale().Equals(FVector::OneVector,.001)) return false;
    const auto Limit=House->Interior->GetUnscaledBoxExtent();
    const auto Local=House->Interior->GetComponentTransform().InverseTransformPosition(Centre);
    const double Height=H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return !Local.ContainsNaN() && FMath::Abs(Local.X)+Radius+5.<Limit.X &&
           FMath::Abs(Local.Y)+Radius+5.<Limit.Y && FMath::Abs(Local.Z)+Height<Limit.Z;
#else
    return false;
#endif
}

namespace Page
{
using EBMBook::FContext;
using EBMBook::FView;

static TArray<FStop> Choices(const FContext& C)
{
    TArray<FStop> List;
    if(!Enabled()) return List;
    auto* StartPoint=Start(C.Hero);
    if(!StartPoint) return List;
    List.Add(FStop{StartPoint,Camp,TEXT("Woodland tent"),StartPoint->GetActorTransform()});
#if defined(EBM_HOME_RIDE)
    if(C.Hero.FindComponentByClass<UEBMHomeKeys>())
        for(const auto& Entry:EBMHomes::Sites)
        {
            if(!EBMHomes::Owned(C.Session,Entry.Id)) continue;
            if(auto* Site=EBMHomes::Address(C.Hero.GetWorld(),Entry.Id))
                List.Add(FStop{Site,Entry.Id,Entry.Name,Site->GetActorTransform()});
        }
#endif
    return List;
}

static FString Token(const FStop& Place,const FArrival& Spot,int32 Balance)
{
    // The book also compares the live session and revision and requires
    // the same caption. A newly obstructed or moved offer must be reread.
    return FString::Printf(TEXT("return.%s.%u.%u.%d.%.1f.%.1f.%.1f.%.1f"),*Place.Key,
        Place.Marker->GetUniqueID(),Spot.Support->GetUniqueID(),Balance,Spot.Centre.X,
        Spot.Centre.Y,Spot.Centre.Z,Spot.Facing.Yaw);
}

static void Show(const FContext& C,const FString& Topic,FView& View)
{
    View.Tag=TEXT("TRAVEL   /   HOME");
    View.Heading=TEXT("Go straight home");
    View.Text=TEXT("A quick ride costs \u00a340. Your adventure stays open. Loose rewards still need to be secured at the shop.");
    if(!Enabled()){View.Text=TEXT("Home rides are closed in this build.");return;}
    const auto List=Choices(C);
    if(List.IsEmpty()){View.Hint=TEXT("The campsite has to be available in this world.");return;}
    if(Topic.IsEmpty())
    {
        View.Detail=FString::Printf(TEXT("In your wallet   \u00a3%d"),C.Hero.Money);
        View.Hint=TEXT("Only your tent and homes with a key and a fitted arrival area can appear.");
        for(const auto& Stop:List) View.Link(Stop.Key,Stop.Name);
        return;
    }
    const auto* Stop=List.FindByPredicate([&](const FStop& Candidate){return Candidate.Key==Topic;});
    if(!Stop) {View.Hint=TEXT("This home is unavailable. Your money is safe.");return;}
    View.Heading=Stop->Name;
    if(!ClearToLeave(C.Hero,View.Hint)) return;
    if(FVector::Dist(C.Hero.GetActorLocation(),Stop->Frame.GetLocation())<650.)
    {
        View.Hint=TEXT("You are already close. Keep your money and walk the last few steps.");
        return;
    }
    if(C.Hero.Money<Fare)
    {
        View.Hint=FString::Printf(TEXT("You need \u00a3%d more. Walking is free."),Fare-C.Hero.Money);
        return;
    }
    FArrival Spot;
    if(!Arrival(C.Hero,*Stop,Spot))
    {
        View.Hint=TEXT("We cannot find a clear spot to put you down. Please try later.");
        return;
    }
    View.Detail=FString::Printf(TEXT("Wallet   \u00a3%d      After the trip   \u00a3%d"),C.Hero.Money,C.Hero.Money-Fare);
    View.Hint=TEXT("You will arrive on foot. Save as usual to keep your progress.");
    View.Offer(Token(*Stop,Spot,C.Hero.Money),
        FString::Printf(TEXT("Go to %s for \u00a3%d"),*Stop->Name,Fare),true);
}

static FString Use(const FContext& C,const FString& Topic,const FString& Action)
{
    FString Why;
    if(!ClearToLeave(C.Hero,Why)) return Why;
    for(const auto& Stop:Choices(C))
    {
        if(Stop.Key!=Topic || FVector::Dist(C.Hero.GetActorLocation(),Stop.Frame.GetLocation())<650.) continue;
        FArrival Destination;
        if(Arrival(C.Hero,Stop,Destination) && Token(Stop,Destination,C.Hero.Money)==Action)
            return Travel(C.Hero,Stop,Destination);
    }
    return TEXT("That destination changed. Choose again. No fare was taken.");
}
static EBMBook::FRegister Section({TEXT("homeride"),TEXT("Go straight home"),96,&Show,&Use});
}
#endif
}
#if defined(EBM_HOME_RIDE)
#undef EBM_HOME_RIDE
#endif
#if defined(EBM_CAMP_RIDE)
#undef EBM_CAMP_RIDE
#endif

