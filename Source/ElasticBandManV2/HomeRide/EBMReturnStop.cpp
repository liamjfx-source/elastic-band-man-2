#if __has_include("../Journey/EBMJourney.h") && __has_include("../Storybook/EBMStorybook.h") && __has_include("../EBMProfileStore.h")
#include "EBMReturnStop.h"
#include "../EBMProfileStore.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#if __has_include("Engine/ScopedMovementUpdate.h")
#include "Engine/ScopedMovementUpdate.h"
#endif
#if __has_include("../MeridianTaxi/EBMSkyTaxi.h")
#include "../MeridianTaxi/EBMSkyTaxi.h"
#endif

namespace EBMHomeRide
{
namespace Safety
{
// Later source additions are optional to the #145 donor. Read their actual
// owner only when it exists. Never cancel another skill in order to travel.
template<class T> static auto Reaching(T& H,int) -> decltype(H.ReachHand.Active())
    {return H.ReachHand.Active();}
template<class T> static bool Reaching(T&,long) {return false;}
template<class T> static auto Rolling(T& H,int) -> decltype(H.CoilRoll.Busy())
    {return H.CoilRoll.Busy();}
template<class T> static bool Rolling(T&,long) {return false;}

static bool Free(AEBMCharacter& H)
{
    const auto* W=H.GetWorld();
    const auto* PC=Cast<AEBMController>(H.GetController());
    auto* M=H.GetCharacterMovement();
    const auto* Body=H.GetCapsuleComponent();
    if(!W || W->GetNetMode()!=NM_Standalone || !W->IsPaused() || !PC || PC->GetPawn()!=&H ||
       PC->GetViewTarget()!=&H || !PC->IsLocalController() || !H.IsActorTickEnabled() ||
       !M || M->MovementMode!=MOVE_Walking || H.bIsCrouched || H.Swing.Active() ||
       !Body || H.GetRootComponent()!=Body || !Body->IsRegistered() || !Body->IsQueryCollisionEnabled() ||
       Body->IsSimulatingPhysics() || Reaching(H,0) || Rolling(H,0) || !EBMBook::Ready(H) ||
       !AEBMController::CanFreeSwing(H)) return false;
#if __has_include("../MeridianTaxi/EBMSkyTaxi.h")
    if(UEBMSkyTaxiService::Busy(*PC)) return false;
#endif
    return true;
}

static bool Fixed(const UPrimitiveComponent* Part)
{
    return IsValid(Part) && Part->IsRegistered() && IsValid(Part->GetOwner()) &&
           Part->GetMobility()==EComponentMobility::Static && !Part->IsSimulatingPhysics() &&
           Part->IsQueryCollisionEnabled() && Part->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block;
}

static bool Walkable(const FHitResult& Floor,const UCharacterMovementComponent& M)
{
    if(!Floor.IsValidBlockingHit() || !Fixed(Floor.GetComponent()) || !M.IsWalkable(Floor) ||
       Floor.ImpactNormal.Z<.98 || Floor.ImpactPoint.ContainsNaN()) return false;
    const auto* A=Floor.GetActor();
    return A && !A->IsHidden() && !A->IsA<APawn>() && !A->IsA<AEBMNode>();
}

struct FSpace
{
    TArray<FVector> Reservations;
    bool Collect(UWorld& W,const FVector& Origin)
    {
        // Public makers, the ferry lamp and residents use non-blocking
        // geometry. A collision-free capsule alone cannot see these.
        for(TActorIterator<AActor> It(&W);It;++It)
        {
            if(It->IsHidden()) continue;
            const auto P=It->GetActorLocation();
            if(P.ContainsNaN() || FVector::DistSquared(P,Origin)>1550.*1550.) continue;
            if(const auto* Node=Cast<AEBMNode>(*It))
                if(Node->Kind==EEBMKind::Enemy && !Node->bDepleted && Node->HP>0) return false;
            if(FVector::DistSquared(P,Origin)>540.*540.) continue;
            for(const auto& T:It->Tags)
            {
                if(T==TEXT("EBM_HOME_FURNITURE") || T==TEXT("EBM_CYCLE_HELP") ||
                   T==TEXT("EBM_FERRY_LIGHT") || T==TEXT("EBM_FESTIVAL_PROP") ||
                   T.ToString().StartsWith(TEXT("EBM_NEIGHBOUR=")))
                {
                    Reservations.Add(P);
                    break;
                }
            }
        }
        return true;
    }
    bool Room(const FVector& Centre,double Radius) const
    {
        for(const auto& P:Reservations)
            if(FMath::Abs(Centre.Z-P.Z)<235. && FVector::Dist2D(P,Centre)<Radius+150.) return false;
        return true;
    }
};

static bool Vacant(AEBMCharacter& H,const FVector& Centre,double Radius,double Height)
{
    auto* W=H.GetWorld();
    if(!W || Centre.ContainsNaN() || Height<Radius || Radius<1.) return false;
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius+2.),float(Height+1.));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMHomeSpace),false,&H);
    FCollisionObjectQueryParams Other;
    Other.AddObjectTypesToQuery(ECC_Pawn);
    Other.AddObjectTypesToQuery(ECC_Vehicle);
    return !W->OverlapBlockingTestByChannel(Centre,FQuat::Identity,ECC_Pawn,Shape,Q) &&
           !W->OverlapAnyTestByObjectType(Centre,FQuat::Identity,Other,Shape,Q);
}

static bool Ground(AEBMCharacter& H,const FStop& Stop,const FVector& Trial,FArrival& Out,
                   const FSpace& Space,double Radius,double Height)
{
    auto* W=H.GetWorld();
    const auto* M=H.GetCharacterMovement();
    if(!W || !M || !Stop.Marker.IsValid() || Trial.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMHomeFloor),false,&H);
    Q.AddIgnoredActor(Stop.Marker.Get());
    const double Above=Stop.IsCamp()?57.:32.;
    const double Below=Stop.IsCamp()?Height+91.:26.;
    FHitResult Floor;
    if(!W->LineTraceSingleByChannel(Floor,Trial+FVector(0,0,Above),Trial-FVector(0,0,Below),ECC_Pawn,Q) ||
       !Walkable(Floor,*M)) return false;
    const FVector Base=Floor.ImpactPoint;
    const FVector Centre=Base+FVector(0,0,Height+3.);
    if(!Space.Room(Centre,Radius) || !Stop.Allows(H,Centre,Radius) ||
       !Vacant(H,Centre,Radius,Height)) return false;
    // Keep the candidate on this side of a wall and away from a drop.
    const FVector Origin=Stop.Frame.GetLocation();
    const FVector Eye(Origin.X,Origin.Y,Centre.Z);
    if(W->LineTraceTestByChannel(Eye,Centre,ECC_Pawn,Q)) return false;
    for(int32 Index=0;Index<8;++Index)
    {
        const FVector Edge=Base+FRotator(0,Index*45.,0).Vector()*(Radius+5.);
        FHitResult Hinge;
        if(!W->LineTraceSingleByChannel(Hinge,Edge+FVector(0,0,22),Edge-FVector(0,0,22),ECC_Pawn,Q) ||
           !Walkable(Hinge,*M) || FMath::Abs(Hinge.ImpactPoint.Z-Base.Z)>6. ||
           Hinge.GetComponent()!=Floor.GetComponent()) return false;
    }
    // A capsule can fit a pocket from which no ordinary step is possible.
    // Require space and footing for a first step as well as the landing.
    FCollisionQueryParams StepQuery(SCENE_QUERY_STAT(EBMHomeFirstStep),false,&H);
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(Height-1.));
    bool Exit=false;
    for(const double Angle:{0.,45.,-45.,90.,-90.,135.,-135.,180.})
    {
        const FRotator Face(0.,Stop.Frame.Rotator().Yaw+Angle,0.);
        const auto Step=Base+Face.Vector()*(Radius*2.+12.);
        FHitResult Next;
        if(!W->LineTraceSingleByChannel(Next,Step+FVector(0,0,24),Step-FVector(0,0,24),ECC_Pawn,Q) ||
           !Walkable(Next,*M) || FMath::Abs(Base.Z-Next.ImpactPoint.Z)>9.) continue;
        const FVector End=Next.ImpactPoint+FVector(0,0,Height+3.);
        if(!Space.Room(End,Radius) || !Vacant(H,End,Radius,Height) ||
           W->SweepTestByChannel(Centre,End,FQuat::Identity,ECC_Pawn,Shape,StepQuery)) continue;
        Exit=true;
        Out.Facing=Face;
        break;
    }
    if(!Exit) return false;
    Out.Centre=Centre;
    Out.Support=Floor.GetComponent();
    return true;
}
}

bool ClearToLeave(AEBMCharacter& H,FString& Reason)
{
    if(!Enabled()){Reason=TEXT("Home rides are closed in this build.");return false;}
    auto* W=H.GetWorld();
    if(!W || !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() ||
       H.NextCombatAt>double(W->GetTimeSeconds()) || H.Bands<=0)
    {
        Reason=TEXT("Get clear of the fight before travelling.");
        return false;
    }
    const auto* Motion=H.GetCharacterMovement();
    if(!Safety::Free(H) || !Motion || !Motion->CurrentFloor.IsWalkableFloor() ||
       !Safety::Fixed(Motion->CurrentFloor.HitResult.GetComponent()) ||
       (H.GetMovementBase() && !Safety::Fixed(H.GetMovementBase())))
    {
        Reason=TEXT("Leave your ride and stand still on firm ground. Finish your action first.");
        return false;
    }
    return true;
}

bool Arrival(AEBMCharacter& H,const FStop& Stop,FArrival& Destination)
{
    const auto* Body=H.GetCapsuleComponent();
    if(!Body || !Stop.Marker.IsValid() || Stop.Frame.ContainsNaN() ||
       !Stop.Frame.GetScale3D().Equals(FVector::OneVector,.001) ||
       Stop.Frame.GetUnitAxis(EAxis::Z).Z<.9999) return false;
    const double Radius=Body->GetScaledCapsuleRadius(),Height=Body->GetScaledCapsuleHalfHeight();
    if(!FMath::IsFinite(Radius) || !FMath::IsFinite(Height) || Radius<=0. || Height<=Radius+2.) return false;
    Safety::FSpace Space;
    if(!Space.Collect(*H.GetWorld(),Stop.Frame.GetLocation())) return false;
    auto Try=[&](const FVector& Offset)
    {
        return Safety::Ground(H,Stop,Stop.Frame.TransformPosition(Offset),Destination,Space,Radius,Height);
    };
    if(Stop.IsCamp())
    {
        if(Try(FVector::ZeroVector)) return true;
        for(double Span:{119.,208.}) for(int32 K=0;K<8;++K)
            if(Try(FRotator(0,K*45.,0).Vector()*Span)) return true;
    }
    else
    {
        // #124's marker faces out from the working table. Remain inside the
        // registered private box with full capsule and table clearance.
        for(double Side:{0.,84.,-84.,126.,-126.})
            if(Try(FVector(144.,Side,0.))) return true;
    }
    return false;
}

FString Travel(AEBMCharacter& H,const FStop& Stop,const FArrival& Destination)
{
    static bool Moving=false;
    FString Why;
    if(!IsInGameThread() || Moving) return TEXT("This trip is already being handled.");
    TGuardValue<bool> OneTrip(Moving,true);
    if(!ClearToLeave(H,Why) || !EBMProfiles::AtRest(H,false,Why)) return Why;
    auto* Body=H.GetCapsuleComponent();
    auto* Movement=H.GetCharacterMovement();
    auto* PC=Cast<AEBMController>(H.GetController());
    const auto* Session=UEBMJourney::Find(H);
    if(!Body || !Movement || !PC || !Session || !Session->Writable() || !Stop.Marker.IsValid() ||
       Body->IsDeferringMovementUpdates() || !Safety::Fixed(Destination.Support.Get()) ||
       FVector::Dist(H.GetActorLocation(),Stop.Frame.GetLocation())<650.)
        return TEXT("Try again when you are clear of other activities.");
    const auto Stamp=Session->Ticket();
    const double Radius=Body->GetScaledCapsuleRadius();
    const double Height=Body->GetScaledCapsuleHalfHeight();
    EBMJourney::FChange Trip(H);
    if(!Trip.Ready() || !Trip.Spend(Fare)) return Trip.Reason();

    // The fare remains private to Trip until Commit. A failed placement or
    // a stale wallet reverts the root transform before overlap notifications.
    // No actions, gains, energy, equipment or save file operations occur here.
    {
        FScopedMovementUpdate Scope(Body,EScopedUpdate::DeferredUpdates);
        const bool Moved=H.SetActorLocationAndRotation(Destination.Centre,Destination.Facing,
            false,nullptr,ETeleportType::TeleportPhysics);
        const bool Arrived=Moved && UEBMJourney::Find(H)==Session && Stamp.Matches(Session->Ticket()) &&
            H.GetCapsuleComponent()==Body && H.GetController()==PC && PC->GetPawn()==&H &&
            H.GetActorLocation().Equals(Destination.Centre,.5) && H.GetCharacterMovement()==Movement &&
            Safety::Free(H) && Stop.Allows(H,H.GetActorLocation(),Radius) &&
            Safety::Fixed(Destination.Support.Get()) && Safety::Vacant(H,H.GetActorLocation(),Radius,Height);
        if(!Arrived || !Trip.Commit())
        {
            Scope.RevertMove();
            return TEXT("Your trip could not go ahead. No fare was taken.");
        }
        H.CancelElasticPowers();
        H.BandShot.Clear();
        Movement->StopMovementImmediately();
        H.SetBase(Destination.Support.Get());
        Movement->OnTeleported();
        const double Pitch=FMath::Clamp(FMath::UnwindDegrees(PC->GetControlRotation().Pitch),-50.,5.);
        PC->SetControlRotation(FRotator(Pitch,Destination.Facing.Yaw,0));
    }
    return FString::Printf(TEXT("Welcome to %s. Fare paid   \u00a3%d. Save your adventure as usual."),*Stop.Name,Fare);
}
}
#endif

