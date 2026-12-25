#include "EBMPulseStops.h"
#include "../Meridian/EBMMeridianCity.h"
#include "GameFramework/PlayerController.h"
#include "../KitePost/EBMKiteAddresses.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMPulse
{
static bool Requested()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMPulseStops"));
    return On && EBMJourney::Enabled();
}
static const FVector Up(0.,0.,1.);
}

AEBMPulseStops::AEBMPulseStops()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Columns")));
    GetRootComponent()->SetMobility(EComponentMobility::Static);
    Pointer=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bearing"));
    Parcel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Packet"));
    for(auto* Mesh:{Pointer.Get(),Parcel.Get()})
    {
        Mesh->SetupAttachment(GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        Mesh->ComponentTags.Add(TEXT("ebm_night=public.meridianfuture"));
    }
}

void AEBMPulseStops::BeginPlay()
{
    Super::BeginPlay();
    SetActorTickEnabled(false);
    UWorld* W=GetWorld();
    const int32 N=Columns.Num();
    if(!W || W->GetNetMode()!=NM_Standalone || !EBMPulse::Requested() ||
       !ActorHasTag(TEXT("EBM_MERIDIAN_FUTURE")) || !ActorHasTag(TEXT("EBM_PULSE_COLUMNS")) ||
       !PointerArt || !ParcelArt || N<1 || N>4096 || N!=Angles.Num() || N!=Streets.Num() ||
       N!=Cells.Num() || GetActorTransform().ContainsNaN() ||
       !GetActorScale3D().Equals(FVector::OneVector,.0001) ||
       FMath::Abs(GetActorRotation().Pitch)>.01 || FMath::Abs(GetActorRotation().Roll)>.01) return;
    for(int32 I=0;I<N;++I)
    {
        if(Columns[I].ContainsNaN() || !FMath::IsFinite(Angles[I]) ||
           FMath::Abs(Columns[I].Z-8.5)>.1 || Streets[I].IsEmpty() || Streets[I].Len()>60 ||
           !Cells[I].StartsWith(TEXT("SM_Walk_")) || !Cells[I].EndsWith(TEXT("_Structure"))) return;
    }
    for(TActorIterator<AEBMPulseStops> It(W);It;++It) if(*It!=this) return;
    for(TActorIterator<AEBMMeridianCity> It(W);It;++It)
    {
        if(City.IsValid()) return;
        City=*It;
    }
    if(!City.IsValid() || !City->bSiteReleased) return;
    Pointer->SetStaticMesh(PointerArt.Get());
    Parcel->SetStaticMesh(ParcelArt.Get());
    Valid=Pointer->GetStaticMesh()==PointerArt.Get() && Parcel->GetStaticMesh()==ParcelArt.Get();
    SetActorTickEnabled(Valid);
}

bool AEBMPulseStops::Live(const AEBMCharacter& H) const
{
    const auto* C=City.Get();
    if(!Valid || !C || !C->bSiteReleased || !C->IsActorTickEnabled() || C->IsHidden() ||
       !C->ActorHasTag(TEXT("EBM_MERIDIAN_2526")) || C->GetWorld()!=GetWorld() ||
       H.GetWorld()!=GetWorld() || GetNetMode()!=NM_Standalone || !H.HasAuthority() ||
       !H.IsLocallyControlled() || IsHidden() || !GetActorTransform().Equals(C->GetActorTransform(),.01) ||
       !Pointer->IsRegistered() || !Parcel->IsRegistered() || !UEBMJourney::Find(H)) return false;
    return true;
}

AEBMPulseStops* AEBMPulseStops::Directory(AEBMCharacter& H)
{
    if(!EBMPulse::Requested() || !H.GetWorld()) return nullptr;
    AEBMPulseStops* Only=nullptr;
    for(TActorIterator<AEBMPulseStops> It(H.GetWorld());It;++It)
    {
        if(Only || !It->Live(H) || !It->IsActorTickEnabled()) return nullptr;
        Only=*It;
    }
    return Only;
}

FTransform AEBMPulseStops::Frame(int32 I) const
{
    return FTransform(FRotator(0.,Angles[I],0.),Columns[I])*GetActorTransform();
}

bool AEBMPulseStops::Built(AEBMCharacter& H,int32 I) const
{
    if(!Columns.IsValidIndex(I) || !Live(H)) return false;
    const auto X=Frame(I);
    // #108's porcelain cap is Detail. Probe the titanium Structure below it.
    const auto Top=X.TransformPosition(FVector(0.,0.,99.2));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPulseDeck),true,&H);
    FHitResult Hit;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Top+EBMPulse::Up*34.,Top-EBMPulse::Up*20.,
        ECC_Visibility,Q) || !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.95 ||
        !Hit.ImpactPoint.Equals(Top,1.5)) return false;
    auto* S=Cast<UStaticMeshComponent>(Hit.GetComponent());
    auto* A=Hit.GetActor();
    if(!S || !S->IsRegistered() || !S->IsVisible() || !S->GetStaticMesh() ||
       S->GetMobility()!=EComponentMobility::Static || S->GetStaticMesh()->GetName()!=Cells[I] ||
       !A || A->IsHidden() || !A->ActorHasTag(TEXT("EBM_MERIDIAN_FUTURE")) ||
       !A->ActorHasTag(TEXT("EBM_FUTURE_STRUCTURE")) ||
       S->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block) return false;
    const int32 CellX=FMath::FloorToInt(Columns[I].X/18000.);
    const int32 CellY=FMath::FloorToInt(Columns[I].Y/18000.);
    const FTransform Cell=FTransform(FVector((CellX+.5)*18000.,(CellY+.5)*18000.,0.))*GetActorTransform();
    if(!A->GetActorTransform().Equals(Cell,.12)) return false;
    // Confirm the cabinet side and yaw at the panel height.
    const FVector Start=X.TransformPosition(FVector(-81.,0.,76.));
    const FVector End=X.TransformPosition(FVector(-23.,0.,76.));
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Q) ||
       !Hit.IsValidBlockingHit() || Hit.GetComponent()!=S ||
       !Hit.ImpactPoint.Equals(X.TransformPosition(FVector(-35.,0.,76.)),1.5)) return false;
    const FVector Pavement=X.TransformPosition(FVector(-129.,0.,0.));
    return GetWorld()->LineTraceSingleByChannel(Hit,Pavement+EBMPulse::Up*52.,
        Pavement-EBMPulse::Up*24.,ECC_Pawn,Q) && Hit.IsValidBlockingHit() &&
        Hit.ImpactNormal.Z>.97 && Hit.ImpactPoint.Equals(Pavement,4.) &&
        Hit.GetComponent() && Hit.GetComponent()->GetMobility()==EComponentMobility::Static;
}

int32 AEBMPulseStops::Closest(AEBMCharacter& H,double Limit) const
{
    if(!Live(H)) return INDEX_NONE;
    const auto Here=GetActorTransform().InverseTransformPosition(H.GetActorLocation());
    int32 Pick=INDEX_NONE;
    double D=Limit*Limit;
    for(int32 I=0;I<Columns.Num();++I)
    {
        const double HowFar=FVector::DistSquared2D(Here,Columns[I]);
        if(HowFar>=D || FMath::Abs(Here.Z-Columns[I].Z)>300.) continue;
        D=HowFar;
        Pick=I;
    }
    return Pick!=INDEX_NONE && Built(H,Pick)?Pick:INDEX_NONE;
}

bool AEBMPulseStops::Counter(AEBMCharacter& H,int32 I) const
{
    if(!EBMBook::Ready(H) || !H.GetCapsuleComponent() || !Built(H,I)) return false;
    auto* M=H.GetCharacterMovement();
    if(!M || !M->CurrentFloor.IsWalkableFloor()) return false;
    const auto X=Frame(I);
    const auto Feet=H.GetActorLocation()-EBMPulse::Up*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const auto P=X.InverseTransformPosition(Feet);
    if(P.ContainsNaN() || P.X> -62. || P.X< -202. || FMath::Abs(P.Y)>117. || FMath::Abs(P.Z)>14.) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPulseReach),true,&H);
    return !GetWorld()->LineTraceTestByChannel(H.GetActorLocation()+EBMPulse::Up*25.,
        X.TransformPosition(FVector(-47.,0.,83.)),ECC_Visibility,Q);
}

int32 AEBMPulseStops::Destination(AEBMCharacter& H,int32 I,FVector& Door) const
{
    auto* Shops=H.FindComponentByClass<UEBMKitePost>();
    const auto* Run=UEBMJourney::Find(H);
    if(!Shops || !Run || !Columns.IsValidIndex(I) || !Live(H)) return INDEX_NONE;
    const int32 Carry=EBMPost::Bag(*Run);
    if(Carry<INDEX_NONE || Carry>=EBMPost::Count) return INDEX_NONE;
    const int32 Priority=Carry==INDEX_NONE?INDEX_NONE:EBMPost::Destination(Carry);
    const auto Start=Frame(I).GetLocation();
    double Best=TNumericLimits<double>::Max();
    int32 Target=INDEX_NONE;
    for(int32 J=0;J<EBMPost::Count;++J)
    {
        if(Priority!=INDEX_NONE && Priority!=J) continue;
        FTransform Front,Desk;
        if(!Shops->Address(J,Front,Desk) || Front.ContainsNaN()) continue;
        const double D=FVector::DistSquared2D(Start,Front.GetLocation());
        if(D>=Best) continue;
        Best=D;
        Target=J;
        Door=Front.GetLocation();
    }
    return Target;
}

void AEBMPulseStops::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* W=GetWorld();
    if(!W) return;
    const double Now=W->GetTimeSeconds();
    if(!Pending() && Now<Scan)
    {
        if(Pointer->IsVisible() && (!City.IsValid() || !City->bSiteReleased ||
            !City->IsActorTickEnabled())) Pointer->SetVisibility(false);
        return;
    }
    auto* PC=W->GetFirstPlayerController();
    auto* H=PC?Cast<AEBMCharacter>(PC->GetPawn()):nullptr;
    auto* Run=H && Live(*H)?UEBMJourney::Find(*H):nullptr;
    if(!Run || !Run->Writable() || !H->GetActorEnableCollision() || H->IsHidden() ||
       H->GetAttachParentActor() || H->Bands<=0)
    {
        Scan=Now+.65;
        Parcel->SetVisibility(false);
        Pointer->SetVisibility(false);
        Vend=-1.;
        return;
    }
    if(Pending())
    {
        const double T=(Now-Vend)/.95;
        if(T<0. || T>=1. || Customer.Get()!=H || Ticket!=Run->Ticket().Session ||
           !Built(*H,Active) || FVector::Dist2D(Frame(Active).GetLocation(),H->GetActorLocation())>420.)
        {
            Parcel->SetVisibility(false);
            Vend=-1.;
            Scan=Now;
        }
        else
        {
            const double Slide=FMath::SmoothStep(0.,.48,T);
            const double Out=FMath::SmoothStep(.64,1.,T);
            const auto X=Frame(Active);
            const FVector P(-36.-21.*Slide,0.,77.-18.*Slide+22.*Out);
            Parcel->SetWorldLocationAndRotation(X.TransformPosition(P),X.GetRotation());
            Parcel->SetWorldScale3D(FVector(FMath::Max(.01,Slide*(1.-Out))));
            Parcel->SetVisibility(true);
            return;
        }
    }
    Scan=Now+.32;
    const int32 I=Closest(*H,1200.);
    FVector End;
    if(I==INDEX_NONE || Destination(*H,I,End)==INDEX_NONE)
    {
        Pointer->SetVisibility(false);
        return;
    }
    const auto Base=Frame(I).GetLocation();
    const auto Yaw=(End-Base).GetSafeNormal2D().Rotation();
    Pointer->SetWorldLocationAndRotation(Base+EBMPulse::Up*172.,Yaw);
    Pointer->SetVisibility(true);
}

