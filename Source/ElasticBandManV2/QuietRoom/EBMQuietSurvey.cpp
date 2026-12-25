#include "EBMQuietChamber.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMQuiet
{
namespace Survey
{
static bool Marker(const AActor* A)
{
    return IsValid(A) && A->ActorHasTag(TEXT("EBM_HOSTILE_UNDERGROUND")) &&
        !A->GetActorTransform().ContainsNaN() && A->GetActorScale3D().Equals(FVector::OneVector,.001) &&
        A->GetActorUpVector().Z>.99999;
}
static UPrimitiveComponent* Foundation(AEBMCharacter& H,const FVector& At)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRecordFloor),false,&H);
    Q.MobilityType=EQueryMobilityType::Static;
    const FVector Up(0.,0.,19.);
    FHitResult Hit;
    if(!H.GetWorld()->LineTraceSingleByChannel(Hit,At+Up,At-Up,ECC_Pawn,Q) ||
       !Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z<.999 ||
       FMath::Abs(Hit.ImpactPoint.Z-At.Z)>1.5 || !H.GetCharacterMovement()->IsWalkable(Hit)) return nullptr;
    auto* C=Hit.GetComponent();
    if(!IsValid(C) || !C->IsRegistered() || C->GetMobility()!=EComponentMobility::Static ||
       !C->IsVisible() || !IsValid(Hit.GetActor()) || Hit.GetActor()->IsHidden() ||
       !Hit.GetActor()->ActorHasTag(TEXT("EBM_HOSTILE_UNDERGROUND"))) return nullptr;
    return C;
}

static bool Fits(AEBMCharacter& H,const FTransform& Pose,UPrimitiveComponent* Slab)
{
    UWorld* W=H.GetWorld();
    // The body plus a margin must be empty of both solid and visible lab
    // props. Include the actual player in this test before adding any walls.
    const FVector Mid=Pose.TransformPosition(FVector(211.,0.,233.));
    const FVector Half(235.,119.,230.);
    const FCollisionShape Shape=FCollisionShape::MakeBox(Half);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRecordNiche),false);
    if(W->OverlapBlockingTestByChannel(Mid,Pose.GetRotation(),ECC_Pawn,Shape,Q) ||
       W->OverlapBlockingTestByChannel(Mid,Pose.GetRotation(),ECC_Visibility,Shape,Q)) return false;
    const FBox Reserved=FBox(-Half,Half).TransformBy(FTransform(Pose.GetRotation(),Mid));
    for(TActorIterator<AStaticMeshActor> It(W);It;++It)
    {
        const auto* P=It->GetStaticMeshComponent();
        if(P && P!=Slab && P->IsRegistered() && P->IsVisible() && !It->IsHidden() &&
           P->Bounds.GetBox().Intersect(Reserved)) return false;
    }
    for(const double X:{-159.,-40.,0.,111.,216.,328.,425.})
    for(const double Y:{-106.,0.,106.})
        if(Foundation(H,Pose.TransformPosition(FVector(X,Y,0.)))!=Slab) return false;
    // Confirm a full-height approach from the existing aisle all the way
    // to the listening point. Do not remove obstructions or carve terrain.
    const FVector From=Pose.TransformPosition(FVector(-233.,0.,98.));
    const FVector To=Pose.TransformPosition(FVector(278.,0.,98.));
    Q.AddIgnoredActor(&H);
    return !W->SweepTestByChannel(From,To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,94.f),Q);
}
}

bool FSurvey::Search(AEBMCharacter& H)
{
    *this=FSurvey{};
    UWorld* W=H.GetWorld();
    if(!W || !H.GetCharacterMovement() || !H.GetCapsuleComponent()) return false;
    for(TActorIterator<ATargetPoint> It(W);It;++It)
    {
        if(!Survey::Marker(*It)) continue;
        if(It->ActorHasTag(TEXT("EBM_MAP_LANDMARK")) && It->ActorHasTag(TEXT("EBM_MAP_CATEGORY=Lab")) &&
           It->ActorHasTag(TEXT("EBM_MAP_LABEL=Restricted B1 Laboratory")))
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
    if(!Lab.IsValid() || !Arrival.IsValid()) return false;
    Mark=Lab->GetActorTransform();
    if(!Mark.InverseTransformPosition(Arrival->GetActorLocation()).Equals(FVector(-1900.,-220.,0.),3.)) return false;
    auto* Slab=Survey::Foundation(H,Mark.TransformPosition(FVector(0.,0.,-100.)));
    if(!Slab) return false;
    // The pump in #152 is at (0,+138). Leave its call circle, both doors,
    // the lift, every enemy marker and the 4.2 m through aisle untouched.
    for(const double Sign:{-1.,1.})
    for(const double Side:{0.,-32.,32.})
    {
        const FTransform Local(FRotator(0.,Sign*90.,0.),FVector(Side,Sign*351.,-100.));
        const FTransform Try=Local*Mark;
        if(!Survey::Fits(H,Try,Slab)) continue;
        Frame=Try;
        Floor=Slab;
        Ground=Slab->GetComponentTransform();
        return true;
    }
    return false;
}

bool FSurvey::Current() const
{
    const auto* Slab=Floor.Get();
    return Survey::Marker(Lab.Get()) && Survey::Marker(Arrival.Get()) &&
        Lab->GetActorTransform().Equals(Mark,.01) && Lab->ActorHasTag(TEXT("EBM_MAP_LABEL=Restricted B1 Laboratory")) &&
        Arrival->ActorHasTag(TEXT("EBM_HOSTILE_LAB_ARRIVAL_DOWN")) &&
        Mark.InverseTransformPosition(Arrival->GetActorLocation()).Equals(FVector(-1900.,-220.,0.),3.) &&
        Slab && Slab->IsRegistered() && Slab->IsVisible() && Slab->GetMobility()==EComponentMobility::Static &&
        Slab->GetComponentTransform().Equals(Ground,.01) && Slab->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
        Slab->IsCollisionEnabled() && IsValid(Slab->GetOwner()) && !Slab->GetOwner()->IsHidden();
}

bool FSurvey::Reached(AEBMCharacter& H,bool bInside,AActor& Installed) const
{
    if(!Current() || !EBMBook::Ready(H)) return false;
    auto* M=H.GetCharacterMovement();
    auto* Cap=H.GetCapsuleComponent();
    if(!Cap || !M || !M->CurrentFloor.IsWalkableFloor() || M->CurrentFloor.HitResult.GetComponent()!=Floor.Get()) return false;
    const FVector Feet=Cap->GetComponentLocation()-FVector(0.,0.,Cap->GetScaledCapsuleHalfHeight());
    const FVector P=Frame.InverseTransformPosition(Feet);
    if(P.ContainsNaN() || FMath::Abs(P.Z)>7. || FMath::Abs(P.Y)>(bInside?60.:91.)) return false;
    if(bInside?(P.X<199. || P.X>329.):(P.X< -147. || P.X> -31.)) return false;
    if(Survey::Foundation(H,Feet)!=Floor.Get()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMRecordSight),false,&H);
    Q.AddIgnoredActor(&Installed);
    return !H.GetWorld()->LineTraceTestByChannel(H.GetActorLocation()+FVector(0,0,31.),
        Frame.TransformPosition(FVector(bInside?351.:-8.,0.,119.)),ECC_Visibility,Q);
}
}

