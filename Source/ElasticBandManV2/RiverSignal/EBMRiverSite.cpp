#if __has_include("../Workshop/EBMWorkshop.h") && __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMRiverWork.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

namespace EBMRiver
{
namespace Bind
{
static bool Marker(const AActor* Item,const TCHAR* Tag)
{
    return IsValid(Item) && Item->ActorHasTag(Tag) && !Item->GetActorTransform().ContainsNaN() &&
        Item->GetActorScale3D().Equals(FVector::OneVector,.001) && Item->GetActorUpVector().Z>.99999;
}
static bool Fixed(const UPrimitiveComponent* C)
{
    return IsValid(C) && C->IsRegistered() && C->IsVisible() && IsValid(C->GetOwner()) &&
           !C->GetOwner()->IsHidden() && C->GetMobility()==EComponentMobility::Static &&
           !C->IsSimulatingPhysics();
}
static bool Layer(const UStaticMeshComponent* Part,bool Red)
{
    if(!Fixed(Part) || !Part->GetOwner()->ActorHasTag(TEXT("EBM_HOSTILE_CITY_EXPANSION")) ||
       !Part->GetStaticMesh() || Part->GetStaticMesh()->GetPathName()!=TEXT("/Engine/BasicShapes/Cube.Cube") ||
       Part->GetUpVector().Z<.99999 || Part->GetComponentTransform().ContainsNaN()) return false;
    const auto* Mat=Part->GetMaterial(0);
    if(!IsValid(Mat)) return false;
    if(Red)
        return Part->GetComponentScale().Equals(FVector(4.24,3.,.03),.001) &&
            Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
            Mat->GetPathName()==TEXT("/Game/Generated/HostileReach/M_Red_Warning_Fixture.M_Red_Warning_Fixture");
    return Part->GetComponentScale().Equals(FVector(4.50,3.3,.20),.001) &&
            Part->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
            Mat->GetPathName()==TEXT("/Game/Generated/HostileReach/M_Oxidised_Red.M_Oxidised_Red");
}
static UPrimitiveComponent* Ground(AEBMCharacter& H,const FVector& Point,int32 Index)
{
    auto* W=H.GetWorld();
    if(!W || Point.ContainsNaN()) return nullptr;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPumpFloor),false,&H);
    Q.MobilityType=EQueryMobilityType::Static;
    FHitResult Hit;
    if(!W->LineTraceSingleByChannel(Hit,Point+FVector(0,0,37),Point-FVector(0,0,14),ECC_Pawn,Q) ||
       !Hit.IsValidBlockingHit() || !Fixed(Hit.GetComponent()) || Hit.ImpactNormal.Z<.998 ||
       FMath::Abs(Hit.ImpactPoint.Z-Point.Z)>2. || !H.GetCharacterMovement()->IsWalkable(Hit)) return nullptr;
    const auto* A=Hit.GetActor();
    if(!A || !A->ActorHasTag(Index==0?TEXT("EBM_HOSTILE_UNDERGROUND"):TEXT("EBM_HOSTILE_CITY_EXPANSION")))
        return nullptr;
    if(Index==1 && !A->ActorHasTag(TEXT("EBM_MAP_BUILDING"))) return nullptr;
    return Hit.GetComponent();
}

static bool Feet(const AEBMCharacter& H,const UPrimitiveComponent* Floor,FVector& Foot)
{
    const auto* M=H.GetCharacterMovement();
    const auto* C=H.GetCapsuleComponent();
    if(!M || !C || !Fixed(Floor) || !M->IsMovingOnGround() || !M->CurrentFloor.IsWalkableFloor() ||
       M->CurrentFloor.HitResult.GetComponent()!=Floor) return false;
    Foot=C->GetComponentLocation()-FVector(0,0,C->GetScaledCapsuleHalfHeight());
    if(Foot.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPumpContact),false,&H);
    FHitResult Hit;
    return H.GetWorld()->LineTraceSingleByChannel(Hit,Foot+FVector(0,0,17),Foot-FVector(0,0,14),ECC_Pawn,Q) &&
        Hit.IsValidBlockingHit() && Hit.GetComponent()==Floor && Hit.ImpactNormal.Z>.998 &&
        FMath::Abs(Foot.Z-Hit.ImpactPoint.Z)<=7.;
}
}

bool FSite::Find(AEBMCharacter& H)
{
    using namespace Bind;
    auto* W=H.GetWorld();
    if(!W || !H.GetCharacterMovement() || !H.GetCapsuleComponent()) return false;
    *this=FSite{};
    for(TActorIterator<ATargetPoint> It(W);It;++It)
    {
        if(Marker(*It,TEXT("EBM_HOSTILE_CITY_EXPANSION")) && It->ActorHasTag(TEXT("EBM_MAP_LANDMARK")) &&
           It->ActorHasTag(TEXT("EBM_MAP_LABEL=Flooded Works Pump Station")) &&
           It->ActorHasTag(TEXT("EBM_MAP_CATEGORY=Industrial")))
        {
            if(Gate.IsValid()) return false;
            Gate=*It;
        }
        if(!Marker(*It,TEXT("EBM_HOSTILE_UNDERGROUND"))) continue;
        if(It->ActorHasTag(TEXT("EBM_MAP_LABEL=Restricted B1 Laboratory")) &&
           It->ActorHasTag(TEXT("EBM_MAP_CATEGORY=Lab")) && It->ActorHasTag(TEXT("EBM_MAP_LANDMARK")))
        {
            if(Lab.IsValid()) return false;
            Lab=*It;
        }
        if(It->ActorHasTag(TEXT("EBM_HOSTILE_LAB_ARRIVAL_DOWN")))
        {
            if(Arrival.IsValid()) return false;
            Arrival=*It;
        }
    }
    if(!Gate.IsValid() || !Lab.IsValid() || !Arrival.IsValid()) return false;
    Works=Gate->GetActorTransform();
    Below=Lab->GetActorTransform();
    const auto Relative=Below.InverseTransformPosition(Works.GetLocation());
    if(FVector::Dist2D(Relative,FVector(0,-5170.,0))>3. || Relative.Z<2100. ||
       !Below.InverseTransformPosition(Arrival->GetActorLocation()).Equals(FVector(-1900,-220,0),3.) ||
       !Works.GetRotation().Equals(Below.GetRotation(),.001)) return false;

    // The two D sump pieces were authored as a paired visual and raised
    // retaining floor. Only accept their unique match at this station.
    for(TActorIterator<AStaticMeshActor> It(W);It;++It)
    {
        if(!It->ActorHasTag(TEXT("EBM_HOSTILE_CITY_EXPANSION"))) continue;
        auto* C=It->GetStaticMeshComponent();
        if(!C || !Works.GetRotation().Equals(C->GetComponentQuat(),.001)) continue;
        const auto P=Works.InverseTransformPosition(C->GetComponentLocation());
        if(P.Equals(FVector(-899,-2255,21),1.) && Layer(C,true))
        {
            if(Light.IsValid()) return false;
            Light=C;
            Surface=C->GetComponentTransform();
        }
        if(P.Equals(FVector(-899,-2255,10),1.) && Layer(C,false))
        {
            if(Retainer.IsValid()) return false;
            Retainer=C;
            Slab=C->GetComponentTransform();
        }
    }
    if(!Light.IsValid() || !Retainer.IsValid()) return false;
    At[0]=Below.TransformPosition(FVector(0,138,-100));
    At[1]=Works.TransformPosition(FVector(-394,-2287,0));
    At[2]=Works.TransformPosition(FVector(-899,-2306,20));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPumpRoom),false,&H);
    Q.MobilityType=EQueryMobilityType::Static;
    const auto* C=H.GetCapsuleComponent();
    const float Radius=C->GetScaledCapsuleRadius(),Half=C->GetScaledCapsuleHalfHeight();
    for(int32 I=0;I<3;++I)
    {
        Support[I]=Ground(H,At[I],I);
        if(!Support[I].IsValid() || (I==2 && Support[I].Get()!=Retainer.Get())) return false;
        for(const FVector& Edge:{FVector(64,0,0),FVector(-64,0,0),FVector(0,64,0),FVector(0,-64,0)})
            if(Ground(H,At[I]+Works.TransformVectorNoScale(Edge),I)!=Support[I].Get()) return false;
        if(W->OverlapBlockingTestByChannel(At[I]+FVector(0,0,Half+5.),FQuat::Identity,
            ECC_Pawn,FCollisionShape::MakeCapsule(Radius+4.f,Half),Q)) return false;
    }
    return Live();
}

bool FSite::Live() const
{
    if(!Bind::Marker(Gate.Get(),TEXT("EBM_MAP_LABEL=Flooded Works Pump Station")) ||
       !Bind::Marker(Lab.Get(),TEXT("EBM_MAP_LABEL=Restricted B1 Laboratory")) ||
       !Bind::Marker(Arrival.Get(),TEXT("EBM_HOSTILE_LAB_ARRIVAL_DOWN")) ||
       !Gate->GetActorTransform().Equals(Works,.01) || !Lab->GetActorTransform().Equals(Below,.01) ||
       !Below.InverseTransformPosition(Arrival->GetActorLocation()).Equals(FVector(-1900,-220,0),3.) ||
       !Bind::Layer(Light.Get(),true) || !Bind::Layer(Retainer.Get(),false) ||
       !Light->GetComponentTransform().Equals(Surface,.001) ||
       !Retainer->GetComponentTransform().Equals(Slab,.001)) return false;
    for(auto& Part:Support) if(!Bind::Fixed(Part.Get())) return false;
    return true;
}

bool FSite::Standing(const AEBMCharacter& H,int32 Index,double Radius) const
{
    if(Index<0 || Index>2) return false;
    FVector P;
    return Bind::Feet(H,Support[Index].Get(),P) && FMath::Abs(P.Z-At[Index].Z)<8. &&
           FVector::DistSquared2D(P,At[Index])<=Radius*Radius;
}

bool FSite::OnSump(const AEBMCharacter& H) const
{
    FVector P;
    if(!Bind::Feet(H,Retainer.Get(),P)) return false;
    const auto D=Surface.GetRotation().UnrotateVector(P-Surface.GetLocation());
    // The hero's planted centre must be within the visible red face.
    return FMath::Abs(D.X)<=212. && FMath::Abs(D.Y)<=150. && FMath::Abs(D.Z+1.)<8.;
}

double FSite::Distance(const AEBMCharacter& H) const
{
    const FVector P=H.GetActorLocation();
    return FMath::Min3(FVector::Dist(P,At[0]),FVector::Dist(P,At[1]),FVector::Dist(P,At[2]));
}
}
#endif

