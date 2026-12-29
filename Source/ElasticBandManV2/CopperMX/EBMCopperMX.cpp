#include "EBMCopperMeet.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMCopper
{
static TArray<TWeakObjectPtr<AEBMCopperMX>>& Registry()
{
    static TArray<TWeakObjectPtr<AEBMCopperMX>> Circuits;
    return Circuits;
}
}

AEBMCopperMX::AEBMCopperMX()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    Circuit=CreateDefaultSubobject<USplineComponent>(TEXT("DirtCentre"));
    SetRootComponent(Circuit);
    Circuit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Circuit->SetCanEverAffectNavigation(false);
    Circuit->SetHiddenInGame(true);
    Sign=CreateDefaultSubobject<UTextRenderComponent>(TEXT("LapTimer"));
    Sign->SetupAttachment(Circuit);
    Sign->SetAbsolute(true,true,true);
    Sign->SetHiddenInGame(false);
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetVerticalAlignment(EVRTA_TextCenter);
    Sign->SetGenerateOverlapEvents(false);
    Sign->SetCanEverAffectNavigation(false);
    Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sign->SetCastShadow(false);
    Sign->SetTextRenderColor(FColor(248,246,179));
    Sign->SetVisibility(false);
}
UStaticMeshComponent* AEBMCopperMX::Part(const TCHAR* Name,bool StaticOnTrack)
{
    const FString Path=FString::Printf(TEXT("/Game/Generated/CopperMX/MX01/SM_%s.SM_%s"),Name,Name);
    auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
    if(!Asset || !Asset->GetMaterial(0) || Asset->GetPathName()!=Path)return nullptr;
    auto* Piece=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
    AddInstanceComponent(Piece);
    Piece->SetupAttachment(Circuit);
    Piece->SetAbsolute(true,true,true);
    Piece->SetMobility(EComponentMobility::Movable);
    Piece->SetVisibility(false);
    Piece->SetHiddenInGame(false);
    Piece->SetStaticMesh(Asset);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetGenerateOverlapEvents(false);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCastShadow(!StaticOnTrack);
    Piece->RegisterComponent();
    return Piece;
}
void AEBMCopperMX::BeginPlay()
{
    Super::BeginPlay();
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMCopperMX")) ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")) ||
       !EBMJourney::Enabled() || !AEBMController::UnifiedStretchEnabled() ||
       GetNetMode()!=NM_Standalone || !HasAuthority()) return;
    auto New=MakeShared<EBMCopper::FMeet>();
    if(!New->Track.Survey(*Circuit,HalfTrackCm,RampPoints))return;
    for(const TCHAR* Model:{TEXT("Machine"),TEXT("Bar"),TEXT("Knobby"),TEXT("Knobby"),
        TEXT("Swingarm"),TEXT("Swingarm"),TEXT("Stanchion"),TEXT("Stanchion")})
    {
        auto* Mesh=Part(Model);
        if(!Mesh)return;
        Bike.Add(Mesh);
    }
    for(int32 I=0;I<EBMCopper::Gates;++I)
    {
        const auto& Gate=New->Track.Gate[I];
        for(const double Side:{-1.,1.})
        {
            auto* Pole=Part(I==0?TEXT("Start"):TEXT("Flag"),true);
            if(!Pole)return;
            const FVector Wing=FVector::CrossProduct(FVector::UpVector,Gate.F);
            const FVector P=Gate.P+Wing*Side*(New->Track.Width+8.);
            FHitResult Hit;
            if(!EBMCopper::Surface(*GetWorld(),P,164.,164.,this,Hit))return;
            Pole->SetWorldLocationAndRotation(Hit.ImpactPoint,Gate.F.Rotation());
            Markers.Add(Pole);
        }
    }
    auto* Next=Part(TEXT("Turn"),true);
    if(!Next)return;
    Markers.Add(Next);
    Meet=New;
    for(int32 I=0;I<2;++I)Markers[I]->SetVisibility(true);
    EBMCopper::Registry().Add(this);
    SetActorTickEnabled(true);
}
void AEBMCopperMX::Park()
{
    if(Meet)Meet->End();
    for(auto& P:Bike)if(P)P->SetVisibility(false);
    for(int32 I=0;I<Markers.Num();++I)if(Markers[I])Markers[I]->SetVisibility(I<2 && Meet.IsValid());
    Sign->SetVisibility(false);
}
void AEBMCopperMX::EndPlay(const EEndPlayReason::Type Reason)
{
    EBMCopper::Registry().RemoveAll([this](const auto& E){return !E.IsValid() || E.Get()==this;});
    Meet.Reset();
    Super::EndPlay(Reason);
}
AEBMCopperMX* AEBMCopperMX::Find(AEBMCharacter& Hero)
{
    AEBMCopperMX* Result=nullptr;
    for(const auto& Entry:EBMCopper::Registry())
    {
        auto* Site=Entry.Get();
        if(!Site || Hero.GetWorld()!=Site->GetWorld() || !Site->Meet || !Site->IsActorTickEnabled())continue;
        if(Result)return nullptr;
        Result=Site;
    }
    return Result;
}
bool AEBMCopperMX::Ride(AEBMCharacter& Hero)
{
    if(!Meet || Find(Hero)!=this || !Meet->Select(Hero))return false;
    for(auto& Marker:Markers)Marker->SetVisibility(true);
    return true;
}
bool AEBMCopperMX::Return(AEBMCharacter& Hero)
{
    if(!Meet || !Meet->Same(Hero) || !EBMBook::Ready(Hero))return false;
    Park();
    return true;
}
void AEBMCopperMX::Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Out)
{
    if(!IsInGameThread() || !Free || !IsValid(Body))return;
    auto* H=Cast<AEBMCharacter>(Body->GetOwner());
    auto* EventActor=IsValid(H)?Find(*H):nullptr;
    if(EventActor && EventActor->Meet->Selected() && H->GetMesh()==Body)EventActor->Meet->Prepare(*H,Out);
}
bool AEBMCopperMX::Drive(ACharacter* Actor,const FVector& Push,float& Speed,float& Friction,float& Brake)
{
    auto* H=Cast<AEBMCharacter>(Actor);
    auto* A=IsValid(H)?Find(*H):nullptr;
    if(!A || !A->Meet->Selected() || !A->Meet->Rolling(*H) || !FMath::IsFinite(Speed) || Speed<240.f || Speed>800.f ||
       Push.ContainsNaN())return false;
    const FVector Dir=Push.GetSafeNormal2D();
    const auto V=H->GetVelocity().GetSafeNormal2D();
    const double Along=FVector::DotProduct(Dir,V);
    A->Meet->Motor=GFrameCounter;
    if(Along<-.2)return false;
    const double Grade=FVector::DotProduct(H->GetCharacterMovement()->CurrentFloor.HitResult.ImpactNormal,Dir);
    Speed=float(FMath::Min(EBMCopper::Pace,(H->bRunning?1575.:940.)*FMath::Clamp(1.+Grade*.35,.81,1.12)));
    Friction=Dir.IsNearlyZero()?2.4f:4.65f;
    Brake=Dir.IsNearlyZero()?1680.f:2100.f;
    return true;
}
bool AEBMCopperMX::Ramp(ACharacter* Actor,const FVector& Push,float Dt,double& SpeedZ)
{
    if(!FMath::IsFinite(Dt) || Dt<=0.f || Dt>.12f)return false;
    auto* H=Cast<AEBMCharacter>(Actor);
    auto* A=IsValid(H)?Find(*H):nullptr;
    return A && A->Meet->Selected() && A->Meet->Launch(*H,Push,SpeedZ);
}
void AEBMCopperMX::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Meet)return;
    if(!Meet->Selected())
    {
        auto* PC=GetWorld()->GetFirstPlayerController();
        auto* Visitor=IsValid(PC)?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
        const auto& Start=Meet->Track.Gate[0];
        if(!IsValid(Visitor) || FVector::DistSquared(Visitor->GetActorLocation(),Start.P)>FMath::Square(1320.) ||
           !UEBMJourney::Find(*Visitor) || Visitor->IsHidden() || Find(*Visitor)!=this)
        {
            if(Sign->IsVisible())Sign->SetVisibility(false);
            return;
        }
        FVector Eye;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        const FVector Point=Start.P+FVector(0.,0.,266.);
        Sign->SetWorldLocationAndRotation(Point,(Eye-Point).Rotation());
        Sign->SetWorldSize(float(FMath::Clamp(FVector::Dist(Eye,Point)*.009,8.,18.)));
        Sign->SetText(FText::FromString(Meet->Track.AtStart(*Visitor)?
            TEXT("Free dirt bike   /   Adventure Book\nOut and about   /   Copper MX"):
            TEXT("Copper MX   /   Free dirt bike\nStand behind the chequered posts")));
        Sign->SetVisibility(true);
        return;
    }
    auto* H=Meet->Hero.Get();
    if(!H || Find(*H)!=this || !Meet->Free(*H))
    {
        Park();
        return;
    }
    if(!Meet->Contact() || !Meet->Cross(*H,Dt))
    {
        H->Notify(TEXT("Bike returned. Start again between the chequered posts."));
        Park();
        return;
    }
    if(!Meet->Selected()){Park();return;}
    Meet->Linked=GetWorld()->GetTimeSeconds();
    Show();
}

void AEBMCopperMX::Show()
{
    const auto& M=*Meet;
    auto Piece=[&](int32 I,const FTransform& Local)
    {
        Bike[I]->SetWorldTransform(Local*M.Chassis);
        if(!Bike[I]->IsVisible())Bike[I]->SetVisibility(true);
    };
    Piece(0,FTransform::Identity);
    Piece(1,FTransform(M.Steering,FVector(62.,0.,0.)));
    const FQuat Spin(FVector::RightVector,M.Angle);
    Piece(2,FTransform(Spin,M.Wheel[0]));
    Piece(3,FTransform(M.Steering*Spin,M.Wheel[1]));
    for(int32 K=0;K<4;++K)
    {
        const bool Front=K>=2;
        const double Side=K%2?1.:-1.;
        const FVector From=Front?
            FVector(62.,0.,0.)+M.Steering.RotateVector(FVector(-10.,Side*6.,79.)):
            FVector(-6.,Side*7.,37.);
        const FVector Offset(0.,Side*(Front?6.:7.),0.);
        const FVector To=M.Wheel[int32(Front)]+(Front?M.Steering.RotateVector(Offset):Offset);
        const auto Gap=To-From;
        Piece(4+K,FTransform(FRotationMatrix::MakeFromZ(Gap).ToQuat(),From,FVector(1.,1.,Gap.Size()/40.)));
    }
    const int32 GateIndex=M.Next%EBMCopper::Gates;
    const auto& Target=M.Track.Gate[GateIndex];
    auto* PC=Cast<APlayerController>(M.Hero->GetController());
    if(!PC)return;
    FVector Eye;
    FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    const FVector Arrow=Target.P+FVector(0.,0.,294.);
    Markers.Last()->SetWorldLocationAndRotation(Arrow,Target.F.Rotation());
    const FVector At=Arrow+FVector(0.,0.,70.);
    Sign->SetWorldLocationAndRotation(At,(Eye-At).Rotation());
    Sign->SetWorldSize(float(FMath::Clamp(FVector::Dist(Eye,At)*.009,8.,39.)));
    const FString Message=M.Start<0.?FString(TEXT("Cross here to begin")):
        FString::Printf(TEXT("%s %d / %d    %.1f s"),GateIndex?TEXT("Gate"):TEXT("Finish"),
            M.Next,EBMCopper::Gates,GetWorld()->GetTimeSeconds()-M.Start);
    Sign->SetText(FText::FromString(Message));
    Sign->SetVisibility(true);
}
