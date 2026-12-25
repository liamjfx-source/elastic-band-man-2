#include "EBMHopRide.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

UEBMHopStick::UEBMHopStick()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}
bool UEBMHopStick::Ready() const
{
    if(!Ride || !IsRegistered() || Kit.Num()!=int32(UE_ARRAY_COUNT(EBMHop::Models))) return false;
    for(const auto& Part:Kit)
        if(!IsValid(Part.Get()) || !Part->IsRegistered() || !IsValid(Part->GetStaticMesh())) return false;
    return true;
}
void UEBMHopStick::Hide()
{
    if(Ride) Ride->Interrupt();
    for(const auto& Piece:Kit)
        if(IsValid(Piece.Get()) && Piece->IsVisible()) Piece->SetVisibility(false);
}

void UEBMHopStick::Install(AEBMCharacter& Hero)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMHopStick")) ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")) ||
       !EBMJourney::Enabled() || !AEBMController::UnifiedStretchEnabled() ||
       Hero.GetNetMode()!=NM_Standalone || !Hero.HasAuthority() || !Hero.GetMesh() ||
       Hero.FindComponentByClass<UEBMHopStick>() || !Cast<UEBMPingMovement>(Hero.GetCharacterMovement())) return;
    TArray<UStaticMesh*> Art;
    for(const auto* Name:EBMHop::Models)
    {
        const FString Path=FString::Printf(TEXT("/Game/Generated/HopStick/P01/SM_%s.SM_%s"),Name,Name);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!Asset || !Asset->GetMaterial(0) || Asset->GetPathName()!=Path) return;
        Art.Add(Asset);
    }
    auto* C=NewObject<UEBMHopStick>(&Hero,NAME_None,RF_Transient);
    Hero.AddInstanceComponent(C);
    C->Ride=MakeShared<EBMHop::FRide>();
    C->RegisterComponent();
    C->AddTickPrerequisiteComponent(Hero.GetMesh());
    C->AddTickPrerequisiteComponent(Hero.GetCharacterMovement());
    for(auto* Model:Art)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(&Hero,NAME_None,RF_Transient);
        Hero.AddInstanceComponent(Piece);
        Piece->SetupAttachment(Hero.GetRootComponent());
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetVisibility(false);
        Piece->SetStaticMesh(Model);
        Piece->RegisterComponent();
        C->Kit.Add(Piece);
    }
    if(!C->Ready()) C->DestroyComponent();
}

bool UEBMHopStick::Available(AEBMCharacter& Hero)
{
    auto* C=Hero.FindComponentByClass<UEBMHopStick>();
    auto* Body=Hero.GetMesh();
    EBMCoilReach::FRig Rig;
    return C && C->Ready() && Body && UEBMCoilAnim::Find(Hero) &&
        Body->GetComponentTransform().GetScale3D().Equals(FVector::OneVector,.02) &&
        Rig.Bind(Body->GetSkeletalMeshAsset()) && Rig.Hands;
}

bool UEBMHopStick::Chosen(AEBMCharacter& Hero)
{
    auto* C=Hero.FindComponentByClass<UEBMHopStick>();
    auto* Game=UEBMJourney::Find(Hero);
    return C && C->Ready() && Game && C->Ride->Session.IsValid() &&
        Game->Ticket().Session==C->Ride->Session && EBMHop::Owns(Hero,*Game);
}

bool UEBMHopStick::Select(AEBMCharacter& Hero,bool bOn)
{
    auto* C=Hero.FindComponentByClass<UEBMHopStick>();
    auto* Game=UEBMJourney::Find(Hero);
    if(!C || !C->Ready() || !Game || !EBMBook::Ready(Hero)) return false;
    if(bOn && (!Available(Hero) || !EBMHop::Owns(Hero,*Game) || Game->Get(TEXT("skateclub"),TEXT("wear"))))
        return false;
    C->Hide();
    *C->Ride=EBMHop::FRide{};
    return !bOn || C->Ride->Bind(Hero,*Game);
}

void UEBMHopStick::Capture(USkeletalMeshComponent* Mesh,bool bAvailable,bool bGrounded,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !bAvailable || !IsValid(Mesh)) return;
    auto* H=Cast<AEBMCharacter>(Mesh->GetOwner());
    auto* C=IsValid(H)?H->FindComponentByClass<UEBMHopStick>():nullptr;
    if(!C || !C->Ready() || !C->Ride->Session.IsValid() || (!bGrounded && !C->Ride->bAir)) return;
    if(H->GetMesh()!=Mesh || !C->Ride->Free(*H,UEBMJourney::Find(*H)) || !C->Ride->Prepare(*H,Out))
        C->Hide();
}

bool UEBMHopStick::Spring(ACharacter* Character,const FVector& Acceleration,float Dt,double& SpeedZ)
{
    if(!IsInGameThread() || !FMath::IsFinite(Dt) || Dt<=0.f || Dt>.12f) return false;
    auto* H=Cast<AEBMCharacter>(Character);
    auto* C=IsValid(H)?H->FindComponentByClass<UEBMHopStick>():nullptr;
    return C && C->Ready() && C->Ride->Session.IsValid() &&
        C->Ride->Free(*H,UEBMJourney::Find(*H)) && C->Ride->Permit(*H,Acceleration,SpeedZ);
}

void UEBMHopStick::TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Dt,Group,Function);
    using namespace EBMHop;
    if(!Ride || !Ride->Session.IsValid()) return;
    auto* H=Cast<AEBMCharacter>(GetOwner());
    auto* Run=IsValid(H)?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Ready() || Run->Ticket().Session!=Ride->Session || !Owns(*H,*Run) ||
        Run->Get(TEXT("skateclub"),TEXT("wear")) || !H->GetMesh() || Ride->Mesh.Get()!=H->GetMesh() ||
        !Ride->Asset.IsValid() || H->GetMesh()->GetSkeletalMeshAsset()!=Ride->Asset.Get())
    {
        Hide();
        *Ride=FRide{};
        return;
    }
    if(!Ride->Free(*H,Run) || !Ride->Contact() || !FMath::IsFinite(Dt) || Dt<=0.f || Dt>.14f)
    {
        Hide();
        return;
    }

    const double Now=H->GetWorld()->GetTimeSeconds();
    const FVector Pos=H->GetActorLocation();
    if(Ride->bAir)
    {
        const double Time=Now-Ride->Launched;
        if(Time<0. || Time>1.55 || Pos.ContainsNaN() || Now-Ride->LastLinked>.18 ||
           FVector::Dist(Pos,Ride->Last)>1450.*Dt+18.)
        {Hide();return;}
        Ride->Last=Pos;
        Ride->Height=FMath::Max(Ride->Height,Pos.Z-Ride->Start.Z);
        auto* M=H->GetCharacterMovement();
        if(M->IsFalling())
        {
            if(M->Velocity.Z>45.) Ride->bRisen=true;
            if(Ride->bRisen && M->Velocity.Z< -45.) Ride->bDown=true;
        }
        else
        {
            const bool Full=Ride->bDown && Time>=.38 && Ride->Height>=42. && Ride->Height<145. &&
                FMath::Abs(Pos.Z-Ride->Start.Z)<=55. && FVector::Dist2D(Pos,Ride->Start)>68.;
            Ride->bAir=false;
            Ride->Next=Now+.11;
            if(Full && Run->Get(Page,TEXT("landings"))<Finish) Land(*H);
        }
    }
    Ride->LastLinked=Now;
    const int32 Pins=Ribbons(int32(Run->Get(Page,TEXT("landings"))));
    for(int32 I=0;I<Kit.Num();++I)
    {
        auto* Part=Kit[I].Get();
        const bool Show=I<3+Pins;
        if(Show)
        {
            FTransform Local=FTransform::Identity;
            if(I==1) Local.SetScale3D(FVector(1.,1.,(Ride->Seat-2.)/(Rest-2.)));
            if(I==1) Local.SetLocation(FVector(0.,0.,2.));
            if(I==2) Local.SetLocation(FVector(0.,0.,Ride->Seat));
            if(I>=3)
            {
                const double Side=I==4?-1.:1.;
                const double Turn=11.*FMath::Sin(8.*Now+I);
                Local=FTransform(FRotator(11.+Turn,Side*13.,0.),FVector(5.,Side*(I==5?21.4:24.6),Ride->Seat+GripZ));
            }
            Part->SetWorldTransform(Local*Ride->Tool);
        }
        if(Part->IsVisible()!=Show) Part->SetVisibility(Show);
    }
}

void UEBMHopStick::EndPlay(const EEndPlayReason::Type Reason)
{
    Hide();
    Ride.Reset();
    for(const auto& P:Kit) if(IsValid(P.Get())) P->DestroyComponent();
    Kit.Reset();
    Super::EndPlay(Reason);
}

