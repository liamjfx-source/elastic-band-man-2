#include "EBMStreetRide.h"
#include "Engine/StaticMesh.h"
#if __has_include("../HopStick/EBMHopStick.h")
#include "../HopStick/EBMHopStick.h"
#endif
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UEBMRideClub::UEBMRideClub()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}
bool UEBMRideClub::Ready() const
{
    if(!Rider || !IsRegistered() || Parts.Num()!=EBMStreetRide::Pool || Library.Num()!=int32(UE_ARRAY_COUNT(EBMStreetRide::Models))) return false;
    for(const auto& Part:Parts)
        if(!IsValid(Part.Get()) || !Part->IsRegistered() || !IsValid(Part->GetStaticMesh())) return false;
    return true;
}
void UEBMRideClub::Hide()
{
    if(Rider) Rider->Interrupt();
    for(const auto& Piece:Parts)
        if(IsValid(Piece.Get()) && Piece->IsVisible()) Piece->SetVisibility(false);
}

void UEBMRideClub::Install(AEBMCharacter& Hero)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMRideClub")) ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")) ||
       !EBMJourney::Enabled() || !AEBMController::UnifiedStretchEnabled() ||
       Hero.GetNetMode()!=NM_Standalone || !Hero.HasAuthority() || !Hero.GetMesh() ||
       Hero.FindComponentByClass<UEBMRideClub>() || !Cast<UEBMPingMovement>(Hero.GetCharacterMovement())) return;
    TArray<UStaticMesh*> Art;
    for(const auto* Name:EBMStreetRide::Models)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/RideClub/R01/SM_%s.SM_%s"),Name,Name);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!Asset || !Asset->GetMaterial(0) || Asset->GetPathName()!=Path) return;
        Art.Add(Asset);
    }
    auto* C=NewObject<UEBMRideClub>(&Hero,NAME_None,RF_Transient);
    Hero.AddInstanceComponent(C);
    C->Rider=MakeShared<EBMStreetRide::FRider>();
    C->RegisterComponent();
    C->AddTickPrerequisiteComponent(Hero.GetMesh());
    C->AddTickPrerequisiteComponent(Hero.GetCharacterMovement());
    for(auto* Model:Art) C->Library.Add(Model);
    for(int32 I=0;I<EBMStreetRide::Pool;++I)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(&Hero,NAME_None,RF_Transient);
        Hero.AddInstanceComponent(Piece);
        Piece->SetupAttachment(Hero.GetRootComponent());
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetVisibility(false);
        Piece->SetStaticMesh(Art[0]);
        Piece->RegisterComponent();
        C->Parts.Add(Piece);
    }
    if(!C->Ready()) C->DestroyComponent();
}

bool UEBMRideClub::Available(AEBMCharacter& Hero)
{
    auto* C=Hero.FindComponentByClass<UEBMRideClub>();
    auto* Body=Hero.GetMesh();
    EBMCoilReach::FRig Rig;
    return C && C->Ready() && Body && UEBMCoilAnim::Find(Hero) &&
        Body->GetComponentTransform().GetScale3D().Equals(FVector::OneVector,.02) &&
        Rig.Bind(Body->GetSkeletalMeshAsset()) && Rig.Hands;
}

bool UEBMRideClub::Other(AEBMCharacter& Hero)
{
    auto* G=UEBMJourney::Find(Hero);
    if(!G || G->Get(TEXT("skateclub"),TEXT("wear"))) return true;
#if __has_include("../HopStick/EBMHopStick.h")
    if(UEBMHopStick::Chosen(Hero)) return true;
#endif
    return false;
}

int32 UEBMRideClub::Chosen(AEBMCharacter& Hero)
{
    auto* C=Hero.FindComponentByClass<UEBMRideClub>();
    auto* G=UEBMJourney::Find(Hero);
    if(!C || !C->Ready() || !G || !C->Rider->Session.IsValid() ||
       C->Rider->Session!=G->Ticket().Session || !EBMStreetRide::Owns(Hero,*G,C->Rider->Type) ||
       Other(Hero)) return INDEX_NONE;
    return C->Rider->Type;
}

bool UEBMRideClub::Select(AEBMCharacter& Hero,int32 Which)
{
    auto* C=Hero.FindComponentByClass<UEBMRideClub>();
    auto* G=UEBMJourney::Find(Hero);
    if(!C || !C->Ready() || !G || !EBMBook::Ready(Hero)) return false;
    EBMStreetRide::FRider Next;
    if(Which!=INDEX_NONE && (!Available(Hero) || Other(Hero) || !EBMStreetRide::Owns(Hero,*G,Which) ||
       !Next.Bind(Hero,*G,Which))) return false;
    C->Hide();
    *C->Rider=Next;
    return true;
}

void UEBMRideClub::Capture(USkeletalMeshComponent* Mesh,bool bFree,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !IsValid(Mesh) || !bFree) return;
    auto* Hero=Cast<AEBMCharacter>(Mesh->GetOwner());
    auto* C=IsValid(Hero)?Hero->FindComponentByClass<UEBMRideClub>():nullptr;
    if(!C || !C->Ready() || !C->Rider->Session.IsValid())return;
    if(Mesh!=Hero->GetMesh() || !C->Rider->Free(*Hero,UEBMJourney::Find(*Hero)) ||
       !C->Rider->Prepare(*Hero,Out)) C->Hide();
}

bool UEBMRideClub::Coast(ACharacter* Actor,const FVector& Push,float& Speed,float& Friction,float& Brake)
{
    if(!IsInGameThread() || !FMath::IsFinite(Speed) || Speed<240.f || Speed>800.f || Push.ContainsNaN()) return false;
    auto* Hero=Cast<AEBMCharacter>(Actor);
    auto* C=IsValid(Hero)?Hero->FindComponentByClass<UEBMRideClub>():nullptr;
    if(!C || !C->Ready() || !C->Rider->Session.IsValid() ||
       !C->Rider->Free(*Hero,UEBMJourney::Find(*Hero)))return false;
    auto& R=*C->Rider;
    const double Age=Hero->GetWorld()->GetTimeSeconds()-R.Linked;
    if(R.Linked<0. || Age<0. || Age>.14)return false;
    const auto& S=EBMStreetRide::Kits[R.Type];
    const FVector Direction=Push.GetSafeNormal2D();
    const FVector Facing=Hero->GetVelocity().GetSafeNormal2D();
    const FVector Floor=Hero->GetCharacterMovement()->CurrentFloor.HitResult.ImpactNormal;
    const double Grade=FVector::DotProduct(Floor,Direction);
    const double Drag=R.Type==EBMStreetRide::Mountain?.43:.81;
    const double Along=FVector::DotProduct(Direction,Facing);
    if(Along<-.25) return false; // Preserve the ordinary strong reverse brake.
    Speed=float(FMath::Min(S.Top,double(Speed)*FMath::Clamp(S.Boost+Drag*Grade,1.08,1.92)));
    const bool Idle=Direction.IsNearlyZero();
    Friction=Idle?1.28f:(R.Type==EBMStreetRide::BMX?5.7f:3.7f);
    Brake=Idle?990.f:1400.f;
    R.Driven=GFrameCounter;
    return true;
}

void UEBMRideClub::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Group,Function);
    if(!Rider || !Rider->Session.IsValid())return;
    auto* Hero=Cast<AEBMCharacter>(GetOwner());
    auto* Game=IsValid(Hero)?UEBMJourney::Find(*Hero):nullptr;
    if(!Game || !Ready() || Rider->Session!=Game->Ticket().Session ||
       !EBMStreetRide::Owns(*Hero,*Game,Rider->Type) || Other(*Hero) ||
       !Hero->GetMesh() || Rider->Mesh.Get()!=Hero->GetMesh() || !Rider->Asset.IsValid() ||
       Rider->Asset.Get()!=Hero->GetMesh()->GetSkeletalMeshAsset())
    {
        Hide();
        *Rider=EBMStreetRide::FRider{};
        return;
    }
    if(!FMath::IsFinite(Dt) || Dt<=0.f || Dt>.14f || !Rider->Free(*Hero,Game) || !Rider->Contact())
    {
        Hide();
        return;
    }
    Rider->Judge(*Hero,Dt);
    Rider->Linked=Hero->GetWorld()->GetTimeSeconds();
    Draw();
}
void UEBMRideClub::EndPlay(const EEndPlayReason::Type Reason)
{
    Hide();
    Rider.Reset();
    for(const auto& Part:Parts) if(IsValid(Part.Get()))Part->DestroyComponent();
    Parts.Reset();
    Library.Reset();
    Super::EndPlay(Reason);
}
