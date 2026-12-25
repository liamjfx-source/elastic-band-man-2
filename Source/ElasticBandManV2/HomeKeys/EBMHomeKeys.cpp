#include "EBMHomeKeys.h"
#include "../EBMWorld.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AEBMHomeSite::AEBMHomeSite()
{
    auto* Marker=CreateDefaultSubobject<USceneComponent>(TEXT("Floor"));
    SetRootComponent(Marker);
    Interior=CreateDefaultSubobject<UBoxComponent>(TEXT("Inside"));
    Interior->SetupAttachment(Marker);
    Interior->SetBoxExtent(FVector(200,200,120));
    Interior->SetRelativeLocation(FVector(0,0,120));
    Interior->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Interior->SetGenerateOverlapEvents(false);
    Interior->SetCanEverAffectNavigation(false);
    Interior->SetHiddenInGame(true);
}
bool AEBMHomeSite::Inside(const AEBMCharacter& H) const
{
    if(!Interior || GetWorld()!=H.GetWorld()) return false;
    const FVector L=Interior->GetComponentTransform().InverseTransformPosition(H.GetActorLocation());
    const FVector E=Interior->GetUnscaledBoxExtent();
    return !L.ContainsNaN() && FMath::Abs(L.X)<E.X && FMath::Abs(L.Y)<E.Y && FMath::Abs(L.Z)<E.Z;
}

#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../Workshop/EBMWorkshop.h")
#define EBM_HAVE_HOMES 1
#include "EBMListings.h"
#include "EBMHomeFurniture.h"

namespace EBMHomes
{
bool Enabled()
{
    return EBMJourney::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("EBMHomeKeys"));
}

AEBMHomeSite* Address(UWorld* W,const FString& Id)
{
    if(!W || !Enabled() || !Listing(Id)) return nullptr;
    AEBMHomeSite* Home=nullptr;
    for(TActorIterator<AEBMHomeSite> It(W);It;++It)
    {
        if(It->Listing!=FName(*Id)) continue;
        if(Home || !IsValid(It->Door.Get()) || It->Door->GetWorld()!=W ||
           !It->Door->ActorHasTag(TEXT("EBM_HOME_CONTROLLED")) ||
           !It->Interior || !It->Interior->IsRegistered()) return nullptr;
        Home=*It;
    }
    if(!Home) return nullptr;
    for(TActorIterator<AEBMHomeSite> It(W);It;++It)
        if(*It!=Home && It->Door==Home->Door) return nullptr;
    return Home;
}

struct FHousehold
{
    FGuid Session;
    double Time[UE_ARRAY_COUNT(Work)]{};
    FFurniture Room;
    void Clear()
    {
        Session.Invalidate();
        for(auto& T:Time) T=0.;
        Room.Reset();
    }

    void Earn(AEBMCharacter& H,UEBMJourney& Run,float Dt)
    {
        if(!Run.Writable() || H.Bands<=0 || !FMath::IsFinite(Dt) || Dt<=0.f ||
           H.GetWorld()->IsPaused() || !Enabled()) return;
        const auto Clock=EBMLocalTime::Read(H.GetWorld());
        if(!Clock.bAvailable) return;
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Work));++I)
        {
            const auto& B=Work[I];
            if(!Run.Get(Page,Key(B.Id,TEXT("owner")))){Time[I]=0.;continue;}
            if(!Clock.Open(B.Start,B.End)) continue;
            // Only accumulated game time in this session. Never infer
            // profits from a wall clock, save timestamp or a date change.
            Time[I]=FMath::Min(61.,Time[I]+FMath::Min(1.,double(Dt)));
            if(Time[I]<60.) continue;
            const FString Due=Key(B.Id,TEXT("due"));
            if(Run.Get(Page,Due)>MAX_int32-B.Rate) continue;
            FChange T(H);
            if(T.Increase(Page,Due,B.Rate) && T.Commit()) Time[I]-=60.;
        }
    }

    void Tick(AEBMCharacter& H,float Dt)
    {
        auto* Run=UEBMJourney::Find(H);
        if(!Run || Session!=Run->Ticket().Session) Clear();
        if(!Run) return;
        Session=Run->Ticket().Session;
        Earn(H,*Run,Dt);
        Room.Refresh(H,*Run);
    }
};
}
#endif

UEBMHomeKeys::UEBMHomeKeys()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=.5f;
}
void UEBMHomeKeys::Install(AEBMCharacter& H)
{
#if defined(EBM_HAVE_HOMES)
    if(!EBMHomes::Enabled() || !H.HasAuthority() || H.GetNetMode()!=NM_Standalone ||
       H.FindComponentByClass<UEBMHomeKeys>()) return;
    auto* C=NewObject<UEBMHomeKeys>(&H,NAME_None,RF_Transient);
    H.AddInstanceComponent(C);
    C->State=MakeShared<EBMHomes::FHousehold>();
    C->RegisterComponent();
#endif
}
void UEBMHomeKeys::RegisterEntrance(AActor& Door)
{
#if defined(EBM_HAVE_HOMES)
    if(!EBMHomes::Enabled() || !Door.HasAuthority() || Door.GetNetMode()!=NM_Standalone) return;
    for(TActorIterator<AEBMHomeSite> It(Door.GetWorld());It;++It)
        if(It->Door.Get()==&Door) {Door.Tags.AddUnique(TEXT("EBM_HOME_CONTROLLED"));return;}
#endif
}
bool UEBMHomeKeys::CanOpen(AEBMCharacter& H,AActor& Door)
{
#if defined(EBM_HAVE_HOMES)
    using namespace EBMHomes;
    if(!EBMHomes::Enabled()) return true;
    if(!Door.ActorHasTag(TEXT("EBM_HOME_CONTROLLED"))) RegisterEntrance(Door);
    if(!Door.ActorHasTag(TEXT("EBM_HOME_CONTROLLED"))) return true;
    if(H.GetWorld()!=Door.GetWorld() || !H.HasAuthority() || H.GetNetMode()!=NM_Standalone) return false;
    auto* Run=UEBMJourney::Find(H);
    for(TActorIterator<AEBMHomeSite> It(H.GetWorld());It;++It)
    {
        if(It->Door.Get()!=&Door) continue;
        if(It->Inside(H)) return true; // never charge or trap someone on exit
        const FString Id=It->Listing.ToString();
        if(Run && Address(H.GetWorld(),Id)==*It && Owned(*Run,Id)) return true;
    }
    H.Notify(TEXT("Private home. Check Homes and keys at the door."));
    return false;
#else
    return true;
#endif
}
FString UEBMHomeKeys::Here() const
{
#if defined(EBM_HAVE_HOMES)
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(Run && State && Run->Ticket().Session==State->Session && State->Room.Ready(*H,*Run))
        return State->Room.Id;
#endif
    return {};
}
bool UEBMHomeKeys::AtBench(AEBMCharacter& H)
{
#if defined(EBM_HAVE_HOMES)
    using namespace EBMHomes;
    const auto* C=H.FindComponentByClass<UEBMHomeKeys>();
    const FString Id=C?C->Here():FString();
    auto* Run=UEBMJourney::Find(H);
    return !Id.IsEmpty() && Run && Run->Get(Page,Key(Id,TEXT("bench")))==1 &&
        Ready(H) && C->State->Room.AtTable(H);
#else
    return false;
#endif
}
void UEBMHomeKeys::TickComponent(float Dt,ELevelTick Mode,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Mode,Function);
#if defined(EBM_HAVE_HOMES)
    if(State) if(auto* H=Cast<AEBMCharacter>(GetOwner())) State->Tick(*H,Dt);
#endif
}
void UEBMHomeKeys::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_HAVE_HOMES)
    if(State) State->Clear();
    State.Reset();
#endif
    Super::EndPlay(Reason);
}
#if defined(EBM_HAVE_HOMES)
#undef EBM_HAVE_HOMES
#endif

