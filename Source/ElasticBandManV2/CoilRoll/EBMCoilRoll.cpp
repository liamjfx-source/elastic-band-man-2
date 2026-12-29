#include "EBMCoilRoll.h"
#include "../EBMWorld.h"
#include "../EBMProgression.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMCoilRoll
{
namespace
{
float FoldHeight(const UCapsuleComponent& C){return C.GetUnscaledCapsuleRadius()+4.f;}
bool MayFold(AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    auto* C=Cast<APlayerController>(H.GetController());
    auto* M=H.GetCharacterMovement();
    return W && W->GetNetMode()==NM_Standalone && !W->IsPaused() && H.HasAuthority() &&
        C && C->IsLocalController() && C->GetPawn()==&H && !C->IsMoveInputIgnored() &&
        !C->IsLookInputIgnored() && M && M->IsMovingOnGround() && H.GetMesh() &&
        H.GetMesh()->IsVisible() && !H.IsHidden() && H.Bands>0 && H.GetActorEnableCollision() &&
        H.GetCapsuleComponent() && H.GetCapsuleComponent()->IsQueryCollisionEnabled() &&
        !H.GetAttachParentActor() && !H.bCharging && !H.bGrappling && !H.IsPlayingRootMotion() &&
        !H.GetActorLocation().ContainsNaN() && !H.GetVelocity().ContainsNaN();
}
}

bool FRoll::Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMCoilRoll"));
    return On;
}

bool FRoll::Gap(AEBMCharacter& H,const FVector& Direction) const
{
    auto* C=H.GetCapsuleComponent();
    auto* W=H.GetWorld();
    const double Radius=C->GetScaledCapsuleRadius();
    const double Half=C->GetScaledCapsuleHalfHeight();
    const double Low=FoldHeight(*C)*C->GetShapeScale();
    if(Direction.IsNearlyZero() || Direction.ContainsNaN() || Low+12.>=Half || Radius<8.) return false;
    const FVector Start=H.GetActorLocation();
    const FVector Up=FVector::UpVector;
    const FVector Ahead=Direction*FMath::Clamp(40.+H.GetVelocity().Size2D()*.115,66.,142.);
    const auto Channel=C->GetCollisionObjectType();
    const FCollisionResponseParams R(C->GetCollisionResponseToChannels());
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMLowOpening),false,&H);
    FHitResult Lintel;
    // First prove a high obstruction. A full-height wall is rejected by
    // the second sweep. The foot radius stays identical throughout.
    const auto HighShape=FCollisionShape::MakeCapsule(float(Radius),float(Half-2.));
    if(!W->SweepSingleByChannel(Lintel,Start,Start+Ahead,FQuat::Identity,Channel,HighShape,Q,R) ||
       !Lintel.IsValidBlockingHit() || Lintel.ImpactPoint.Z<Start.Z-Half+Low*2. ||
       !IsValid(Lintel.GetComponent()) || Lintel.GetComponent()->GetMobility()!=EComponentMobility::Static ||
       Lintel.GetComponent()->ComponentHasTag(TEXT("EBM_NO_SQUEEZE")) ||
       !IsValid(Lintel.GetActor()) || Lintel.GetActor()->ActorHasTag(TEXT("EBM_NO_SQUEEZE"))) return false;
    const FVector Small=Start-Up*(Half-Low-2.);
    const auto LowShape=FCollisionShape::MakeCapsule(float(Radius),float(Low));
    if(W->SweepTestByChannel(Small,Small+Ahead,FQuat::Identity,Channel,LowShape,Q,R)) return false;
    const FVector Base=Start+Ahead-Up*Half;
    FHitResult Floor;
    return W->LineTraceSingleByChannel(Floor,Base+Up*14.,Base-Up*20.,Channel,Q,R) &&
        Floor.IsValidBlockingHit() && H.GetCharacterMovement()->IsWalkable(Floor);
}

void FRoll::Release(AEBMCharacter& H)
{
    auto* M=H.GetCharacterMovement();
    if(!bOwns || !M) return;
    bLeaving=true;
    bManual=false;
    // UnCrouch requests the ordinary CharacterMovement floor/ceiling test.
    // Keep our movement settings until it actually grants a standing body.
    H.UnCrouch();
    if(H.bIsCrouched || M->bWantsToCrouch) return;
    M->MaxWalkSpeedCrouched=PriorSpeed;
    M->SetCrouchedHalfHeight(PriorHalf);
    M->GetNavAgentPropertiesRef().bCanCrouch=bWasAllowed;
    bOwns=bLeaving=false;
    Started=-1.;
    Angle=0.;
}

bool FRoll::Leave(AEBMCharacter& H)
{
    LastTap=-10.;
    bSprint=true;
    Release(H);
    return !bOwns;
}

void FRoll::Step(AEBMCharacter& H,bool Run,bool Free)
{
    if(!Enabled()) return;
    auto* M=H.GetCharacterMovement();
    if(!Free || !MayFold(H)){Leave(H);return;}
    auto* Cap=H.GetCapsuleComponent();
    const double Now=H.GetWorld()->GetTimeSeconds();
    const FVector Requested=H.GetPendingMovementInputVector().GetSafeNormal2D();
    const bool Moving=!Requested.IsNearlyZero() && !Requested.ContainsNaN();
    const bool Press=Run && !bSprint;
    bSprint=Run;
    const bool DoubleTap=Press && Moving && Now>LastTap && Now-LastTap<=.38;
    if(Press) LastTap=Now;
    if(!bOwns)
    {
        if(H.bIsCrouched || M->bWantsToCrouch || !Moving ||
           FoldHeight(*Cap)+12.f>Cap->GetUnscaledCapsuleHalfHeight()) return;
        if(!DoubleTap)
        {
            if(Now<NextProbe && NextProbe-Now<.06) return;
            NextProbe=Now+.045;
            if(!Gap(H,Requested)) return;
        }
        PriorHalf=M->GetCrouchedHalfHeight();
        PriorSpeed=M->MaxWalkSpeedCrouched;
        bWasAllowed=M->GetNavAgentPropertiesRef().bCanCrouch;
        M->GetNavAgentPropertiesRef().bCanCrouch=true;
        M->SetCrouchedHalfHeight(FoldHeight(*Cap));
        bOwns=true;
        bManual=DoubleTap;
        bLeaving=false;
        LastTap=-10.;
        Started=Now;
        Angle=0.;
        Last=H.GetActorLocation();
        H.Crouch();
        if(!M->bWantsToCrouch && !H.bIsCrouched){Release(H);return;}
    }
    const FVector Here=H.GetActorLocation();
    const double Travel=FVector::Dist2D(Here,Last);
    Last=Here;
    if(!FMath::IsFinite(Travel) || Travel>265. || Now<Started) {Leave(H);return;}
    if(H.bIsCrouched)
    {
        const double Radius=FMath::Max(12.,double(Cap->GetScaledCapsuleRadius()));
        const double Direction=FVector::DotProduct(H.GetVelocity(),H.GetActorForwardVector())<0.?-1.:1.;
        Angle=FMath::Fmod(Angle+Direction*Travel/Radius,2.*UE_DOUBLE_PI);
    }
    const double Tier=(EBMProgression::ClampLevel(H.Level(EEBMSkill::Elasticity))-1.)/999.;
    M->MaxWalkSpeedCrouched=bManual?float(755.+155.*Tier):295.f;
    // During a squeeze allow time to get under the lip. From there Unreal
    // keeps the short capsule until it can stand. The player can reverse.
    if(bLeaving || (bManual && (!Run || !Moving)) ||
       (!bManual && (!Moving || Now-Started>.49))) Release(H);
}

bool FRoll::Sample(AEBMCharacter& H,USkeletalMeshComponent& Mesh,EBMCoilReach::FFrame& Out) const
{
    if(!bOwns || !H.bIsCrouched || H.GetMesh()!=&Mesh || H.Bands<=0 ||
       !H.GetCapsuleComponent() || H.GetAttachParentActor() || !H.GetWorld()) return false;
    const FTransform X=Mesh.GetComponentTransform();
    if(X.ContainsNaN() || X.GetScale3D().GetMin()<=.001) return false;
    const double Time=H.GetWorld()->GetTimeSeconds()-Started;
    if(!FMath::IsFinite(Time) || Time<0.) return false;
    EBMCoilReach::FFrame Pose;
    Pose.Active=true;
    Pose.Up=X.InverseTransformVectorNoScale(FVector::UpVector);
    Pose.Ahead=X.InverseTransformVectorNoScale(H.GetActorForwardVector());
    Pose.Side=X.InverseTransformVectorNoScale(H.GetActorRightVector());
    Pose.CurlCentre=X.InverseTransformPosition(H.GetActorLocation()-FVector(0,0,4.));
    Pose.CurlScale=H.GetCapsuleComponent()->GetScaledCapsuleRadius()/(38.*X.GetScale3D().GetMax());
    Pose.CurlAngle=Angle;
    Pose.Curl=FMath::SmoothStep(0.,bManual?.12:.075,Time);
    Out=Pose;
    return true;
}
}

