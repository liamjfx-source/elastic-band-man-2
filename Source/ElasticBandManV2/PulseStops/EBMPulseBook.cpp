#include "EBMPulseStops.h"
#include "../KitePost/EBMKiteAddresses.h"
#include "Engine/World.h"

namespace EBMPulse
{
static const EBMWorkshop::FStock* Pack()
{
    auto* S=EBMWorkshop::Product(TEXT("aid"));
    return S && S->Name && FString(S->Name)==TEXT("Healing bundle") && S->Buy>0?S:nullptr;
}
static FString Quote(int32 I,const EBMWorkshop::FStock& S)
{
    return FString::Printf(TEXT("order.%d.%d"),I,S.Buy);
}
static FString Bearing(const AEBMCharacter& H,const FVector& Goal)
{
    static const TCHAR* const Arrows[]={
        TEXT("ahead"),TEXT("ahead to the right"),TEXT("to your right"),TEXT("back right"),
        TEXT("behind you"),TEXT("back left"),TEXT("to your left"),TEXT("ahead to the left")};
    const FVector D=Goal-H.GetActorLocation();
    const auto Angle=FRotator::NormalizeAxis(D.Rotation().Yaw-H.GetActorRotation().Yaw);
    const int32 Direction=(8+FMath::RoundToInt(Angle/45.))%8;
    return FString::Printf(TEXT("%d m %s"),FMath::RoundToInt(D.Size2D()*.01),Arrows[Direction]);
}
static void Show(const EBMBook::FContext& C,const FString&,EBMBook::FView& V)
{
    auto& H=C.Hero;
    V.Tag=TEXT("MERIDIAN");
    V.Heading=TEXT("Street supplies");
    auto* K=AEBMPulseStops::Directory(H);
    const int32 I=K?K->Closest(H,35000.):INDEX_NONE;
    if(I==INDEX_NONE)
    {
        V.Text=TEXT("Look for a column with three glowing rings on a city pavement.");
        return;
    }
    V.Heading=K->Streets[I];
    const FVector Base=K->Frame(I).GetLocation();
    const bool At=K->Counter(H,I);
    if(!At)
    {
        V.Text=TEXT("Supply column   /   ")+Bearing(H,Base);
        V.Hint=TEXT("Stand on the pavement facing the two bright loops.");
        V.Detail=TEXT("Distances are straight lines from your character.");
        return;
    }
    FVector Goal;
    const int32 J=K->Destination(H,I,Goal);
    if(J!=INDEX_NONE)
    {
        const auto& Site=EBMPost::Sites[J];
        V.Text=FString::Printf(TEXT("%s   /   %s %s"),
            EBMPost::Bag(C.Session)==INDEX_NONE?TEXT("Nearest shop"):TEXT("Your parcel"),Site.Number,Site.Name);
        V.Hint=Bearing(H,Goal)+TEXT(" in a straight line. Follow the pavements.");
    }
    else V.Text=TEXT("Look for the twin loops to buy a healing bundle at any hour.");
    auto* S=Pack();
    if(!S) return;
    V.Detail=FString::Printf(TEXT("GBP %d in hand   /   %d healing bundles"),
        H.Money,H.Inventory.FindRef(S->Name));
    if(K->Pending()) V.Detail=TEXT("Packed. Close the book to see the dispenser.");
    else if(H.Money>=S->Buy && C.Session.Writable())
        V.Offer(Quote(I,*S),FString::Printf(TEXT("Buy one healing bundle   GBP %d"),S->Buy),true);
    else V.Detail+=FString::Printf(TEXT("   /   Price GBP %d"),S->Buy);
}
static FString Use(const EBMBook::FContext& C,const FString& Topic,const FString& Action)
{
    auto* K=AEBMPulseStops::Directory(C.Hero);
    if(K && Topic.IsEmpty()) return K->Buy(C.Hero,K->Closest(C.Hero,256.),Action);
    return TEXT("This counter is unavailable.");
}
static EBMBook::FRegister Chapter({TEXT("pulsestops"),TEXT("Street supplies"),146,Show,Use});
}

FString AEBMPulseStops::Buy(AEBMCharacter& H,int32 I,const FString& Pick)
{
    const auto* S=EBMPulse::Pack();
    auto* Run=UEBMJourney::Find(H);
    if(!S || !Run || !Run->Writable() || Pending() || I==INDEX_NONE || Directory(H)!=this ||
       Closest(H,256.)!=I || !Counter(H,I) || Pick!=EBMPulse::Quote(I,*S))
        return TEXT("Step up to the same column to buy.");
    EBMJourney::FChange Tx(H);
    if(!Tx.Spend(S->Buy) || !Tx.Give(S->Name) ||
       !Tx.Emit(TEXT("Buy"),S->Name) || !Tx.Commit()) return Tx.Reason();
    // Only animation remains. Closing the panel, moving or loading cannot
    // grant a second pack or leave a debit waiting for a world prop.
    Customer=&H;
    Ticket=Run->Ticket().Session;
    Active=I;
    Vend=GetWorld()->GetTimeSeconds();
    return TEXT("One healing bundle is in your backpack.");
}

