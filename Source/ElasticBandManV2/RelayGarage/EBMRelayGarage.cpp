#include "EBMRelayGarage.h"
#if __has_include("../Meridian/EBMMeridianCity.h") && __has_include("../Storybook/EBMStorybook.h")
#define EBM_RELAY_HOST 1
#include "EBMRelayRun.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

namespace EBMRelay
{
static UStaticMesh* Mesh(bool Air,bool Interior,int32 Index)
{
    const FString Path=FString::Printf(TEXT("/Game/Generated/RelayGarage/R01/SM_%s%s%d.SM_%s%s%d"),
        Model(Air).Name,Interior?TEXT("Open"):TEXT("Park"),Index,
        Model(Air).Name,Interior?TEXT("Open"):TEXT("Park"),Index);
    auto* M=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!IsValid(M) || M->GetPathName()!=Path || !IsValid(M->GetMaterial(0)) ||
       M->GetMaterial(0)->GetPathName()!=TEXT("/Game/Generated/RelayGarage/R01/M_Meridian_Metal.M_Meridian_Metal")) return nullptr;
    return M;
}
}

void UEBMRelayGarage::Join(AEBMMeridianCar& Car,UStaticMeshComponent& Body)
{
    const auto* Host=Cast<AEBMMeridianCity>(Car.GetOwner());
    // OpenGarage runs before the city's own tick is enabled. All uses
    // after startup independently recheck live service admission.
    if(!EBMRelay::Enabled() || !IsValid(Host) || !Host->bSiteReleased || Car.GetNetMode()!=NM_Standalone ||
       !Car.HasAuthority() || !IsValid(Body.GetStaticMesh()) || Body.GetOwner()!=&Car ||
       Car.FindComponentByClass<UEBMRelayGarage>()) return;
    auto* G=NewObject<UEBMRelayGarage>(&Car,NAME_None,RF_Transient);
    G->Finish=&Body;
    G->Stock=Body.GetStaticMesh();
    G->Log=MakeShared<EBMRelay::FLog>();
    for(int32 I=1;I<EBMRelay::Colours;++I)
    {
        G->Parked.Add(EBMRelay::Mesh(Car.CanFly(),false,I));
        G->Cabin.Add(EBMRelay::Mesh(Car.CanFly(),true,I));
    }
    Car.AddInstanceComponent(G);
    G->RegisterComponent();
    if(!G->IsRegistered()) G->DestroyComponent();
}

bool UEBMRelayGarage::Available(const AEBMCharacter& H) const
{
    const auto* Car=Cast<AEBMMeridianCar>(GetOwner());
    const auto* B=Finish.Get();
    return IsRegistered() && Log && IsValid(Car) && B && B->GetOwner()==Car && B->IsRegistered() &&
        IsValid(Stock.Get()) && EBMRelay::Released(*Car) && H.GetWorld()==Car->GetWorld();
}

UEBMRelayGarage* UEBMRelayGarage::Find(AEBMCharacter& H,bool Flight)
{
    if(!EBMRelay::Enabled() || !H.GetWorld() || !UEBMJourney::Find(H)) return nullptr;
    UEBMRelayGarage* Match=nullptr;
    for(TActorIterator<AEBMMeridianCar> It(H.GetWorld());It;++It)
    {
        auto* G=It->FindComponentByClass<UEBMRelayGarage>();
        if(It->CanFly()!=Flight || !G || !G->Available(H)) continue;
        if(Match) return nullptr;
        Match=G;
    }
    return Match;
}

bool UEBMRelayGarage::Beside(AEBMCharacter& H) const
{
    auto* Car=Cast<AEBMMeridianCar>(GetOwner());
    if(!Available(H) || !Car->Available() || !H.HasAuthority() || !H.IsLocallyControlled() ||
       !AEBMController::CanFreeSwing(H) || !EBMBook::Ready(H) ||
       FVector::DistSquared(H.GetActorLocation(),Car->GetActorLocation())>395.*395.) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRelayKeys),false,&H);
    Q.AddIgnoredActor(Car);
    return !H.GetWorld()->LineTraceTestByChannel(H.GetActorLocation(),Car->GetActorLocation(),ECC_Pawn,Q) &&
           !H.GetWorld()->LineTraceTestByChannel(H.GetActorLocation(),Car->GetActorLocation(),ECC_Visibility,Q);
}

bool UEBMRelayGarage::CanPaint(int32 Id) const
{
    if(!Finish.IsValid() || !IsValid(Stock.Get())) return false;
    if(!Id) return true;
    return Id>0 && Id<EBMRelay::Colours && Parked.IsValidIndex(Id-1) && Cabin.IsValidIndex(Id-1) &&
        IsValid(Parked[Id-1].Get()) && IsValid(Cabin[Id-1].Get());
}

bool UEBMRelayGarage::Paint(int32 Id)
{
    if(!CanPaint(Id)) return false;
    auto* M=Finish.Get();
    auto* Desired=Id?Parked[Id-1].Get():Stock.Get();
    // Never modify a separate skin system's replacement or any asset.
    auto* Known=Style && Parked.IsValidIndex(Style-1)?Parked[Style-1].Get():Stock.Get();
    if(M->GetStaticMesh()!=Known && M->GetStaticMesh()!=Desired) return false;
    if(M->GetStaticMesh()!=Desired) M->SetStaticMesh(Desired);
    if(M->GetStaticMesh()!=Desired) return false;
    Style=Id;
    return true;
}

bool UEBMRelayGarage::Fit(AEBMCharacter& H)
{
    const auto* Run=UEBMJourney::Find(H);
    auto* Car=Cast<AEBMMeridianCar>(GetOwner());
    if(!Run || !Available(H)) return false;
    const int32 Id=int32(Run->Get(EBMRelay::Page,EBMRelay::Model(Car->CanFly()).Coat));
    if(CanPaint(Id)) return Paint(Id);
    Paint(0);
    return false;
}

void UEBMRelayGarage::Refresh()
{
    auto* Car=Cast<AEBMMeridianCar>(GetOwner());
    if(!IsValid(Car) || !Car->Available()) return;
    auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    if(!H || !Fit(*H)) Paint(0);
}

void UEBMRelayGarage::Seat(AEBMMeridianCar& Car,AEBMCharacter& H,int32& Rounds,double& Best)
{
    auto* G=Car.FindComponentByClass<UEBMRelayGarage>();
    if(!G || !G->Log) return;
    *G->Log=EBMRelay::FLog{};
    Rounds=0;
    Best=0.;
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !G->Available(H) || Find(H,Car.CanFly())!=G){G->Paint(0);return;}
    G->Fit(H);
    G->Log->Driver=&H;
    G->Log->Session=Run->Ticket().Session;
    const auto& M=EBMRelay::Model(Car.CanFly());
    Rounds=int32(Run->Get(EBMRelay::Page,M.Count));
    Best=.1*double(Run->Get(EBMRelay::Page,M.Best));
}

void UEBMRelayGarage::End(AEBMMeridianCar& Car)
{
    if(auto* G=Car.FindComponentByClass<UEBMRelayGarage>(); G && G->Log)
        *G->Log=EBMRelay::FLog{};
}

void UEBMRelayGarage::Sample(AEBMMeridianCar& Car,double Dt,bool Flying)
{
    if(auto* G=Car.FindComponentByClass<UEBMRelayGarage>(); G && G->Log)
        G->Log->Follow(Car,Dt,Flying);
}

double UEBMRelayGarage::Rate(AEBMMeridianCar& Car)
{
    if(auto* G=Car.FindComponentByClass<UEBMRelayGarage>(); G && G->Log)
        if(auto* Run=G->Log->Same(Car))
            if(Run->Get(EBMRelay::Page,EBMRelay::Model(Car.CanFly()).Title)) return 21.;
    return 14.;
}

FString UEBMRelayGarage::Transfer(AEBMMeridianCar& Car,int32 Step,int32 Hub,bool Last,
                                 const FVector& Bay,double Now,bool Supported)
{
    if(auto* G=Car.FindComponentByClass<UEBMRelayGarage>(); G && G->Log)
        return G->Log->Stop(Car,Step,Hub,Last,Bay,Now,Supported);
    return {};
}

UStaticMesh* UEBMRelayGarage::Interior(AEBMMeridianCar& Car,UStaticMesh* Fallback)
{
    if(auto* G=Car.FindComponentByClass<UEBMRelayGarage>(); G && G->Style && G->CanPaint(G->Style))
        return G->Cabin[G->Style-1].Get();
    return Fallback;
}
#endif

UEBMRelayGarage::UEBMRelayGarage()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickInterval=.5f;
}

void UEBMRelayGarage::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F)
{
    Super::TickComponent(Dt,Group,F);
#if defined(EBM_RELAY_HOST)
    Refresh();
#endif
}

void UEBMRelayGarage::EndPlay(const EEndPlayReason::Type Reason)
{
#if defined(EBM_RELAY_HOST)
    if(Reason!=EEndPlayReason::Quit && Reason!=EEndPlayReason::Destroyed) Paint(0);
    Log.Reset();
#endif
    Super::EndPlay(Reason);
}
#if defined(EBM_RELAY_HOST)
#undef EBM_RELAY_HOST
#endif
