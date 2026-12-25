#include "EBMWallSpring.h"
#include "../EBMWorld.h"
#include "../EBMProgression.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMWallSpring
{
namespace
{
bool FallingFree(AEBMCharacter& P)
{
    auto* W=P.GetWorld();
    auto* C=Cast<APlayerController>(P.GetController());
    auto* M=Cast<UEBMPingMovement>(P.GetCharacterMovement());
    auto* B=P.GetCapsuleComponent();
    return W && W->GetNetMode()==NM_Standalone && !W->IsPaused() && P.HasAuthority() &&
        C && C->IsLocalController() && C->GetPawn()==&P && !C->IsMoveInputIgnored() &&
        !C->IsLookInputIgnored() && !P.IsHidden() && P.Bands>0 && !P.GetAttachParentActor() &&
        !P.bCharging && !P.bGrappling && B && P.GetActorEnableCollision() && B->IsQueryCollisionEnabled() &&
        M && M->IsFalling() && !M->InPing() && !P.IsPlayingRootMotion() &&
        !P.GetActorLocation().ContainsNaN() && !P.GetVelocity().ContainsNaN();
}

bool Wall(const UPrimitiveComponent* Surface)
{
    if(!IsValid(Surface) || !Surface->IsRegistered() || !Surface->IsQueryCollisionEnabled() ||
       Surface->GetMobility()!=EComponentMobility::Static || Surface->IsSimulatingPhysics() ||
       Surface->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
       Surface->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
       Surface->ComponentHasTag(TEXT("EBM_NO_GRIP"))) return false;
    const AActor* A=Surface->GetOwner();
    if(!IsValid(A) || A->IsHidden() || A->ActorHasTag(TEXT("EBM_NO_GRIP")) || A->IsA<APawn>()) return false;
    auto* Node=Cast<AEBMNode>(A);
    return !Node || Node->Kind==EEBMKind::Scenery;
}
double Ease(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3.-2.*T);}
}

bool FSpring::Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMWallSpring"));
    return On;
}

bool FSpring::Update(AEBMCharacter& P,bool Fresh,bool Free)
{
    if(!Enabled()) return false;
    if(!Free || !FallingFree(P))
    {
        if(P.GetCharacterMovement() && P.GetCharacterMovement()->IsFalling())
        {
            // Opening a panel is not a landing and cannot recharge this face.
            bBuffered=false;
            Support.Reset();
        }
        else Clear();
        return false;
    }
    const double Time=P.GetWorld()->GetTimeSeconds();
    if(!FMath::IsFinite(Time) || Time<Start || Time<Pressed) {Clear();return false;}
    if(Fresh && (Start<0. || Time-Start>.2))
    {
        // Give younger players a small early-press window when flying at
        // a wall. A jump without a surface keeps the old hold-to-charge path.
        const FVector Move=P.GetLastMovementInputVector().GetSafeNormal2D();
        const FVector In=P.GetVelocity().GetSafeNormal2D();
        Intent=Move.IsNearlyZero()?In:Move;
        if(Intent.IsNearlyZero()) Intent=P.GetActorForwardVector().GetSafeNormal2D();
        if(Intent.ContainsNaN() || Intent.IsNearlyZero()) return false;
        if(Push(P,Time)) return true;
        const double Approach=FVector::DotProduct(P.GetVelocity(),Intent);
        if(Approach<100.) return false;
        const FVector O=P.GetActorLocation();
        const double Depth=P.GetCapsuleComponent()->GetScaledCapsuleRadius()+
            FMath::Min(120.,.15*Approach)+18.;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSpringEarly),false,&P);
        FHitResult Hit;
        if(!P.GetWorld()->LineTraceSingleByChannel(Hit,O,O+Intent*Depth,ECC_Visibility,Q) ||
           !Hit.IsValidBlockingHit() || !Wall(Hit.GetComponent()) ||
           FMath::Abs(Hit.ImpactNormal.Z)>.14 || FVector::DotProduct(Intent,Hit.ImpactNormal)>-.5)
            return false;
        bBuffered=true;
        Pressed=Time;
        return true;
    }

    if(bBuffered)
    {
        if(Time-Pressed>.16 || FVector::DotProduct(P.GetVelocity(),Intent)<-50.) bBuffered=false;
        else if(Push(P,Time)) bBuffered=false;
    }
    return false;
}

bool FSpring::Push(AEBMCharacter& P,double Time)
{
    UCapsuleComponent* Body=P.GetCapsuleComponent();
    const double Radius=Body->GetScaledCapsuleRadius();
    const double Half=Body->GetScaledCapsuleHalfHeight();
    if(Radius<12. || Half<Radius) return false;
    const FVector O=P.GetActorLocation(),Z=FVector::UpVector;
    const FVector V=P.GetVelocity();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMWallSpring),false,&P);
    const FCollisionResponseParams R(Body->GetCollisionResponseToChannels());
    const auto Channel=Body->GetCollisionObjectType();
    FHitResult Hit;
    const auto Waist=FCollisionShape::MakeSphere(float(Radius-2.));
    if(!P.GetWorld()->SweepSingleByChannel(Hit,O,O+Intent*30.,FQuat::Identity,Channel,Waist,Q,R) ||
       !Hit.IsValidBlockingHit() || !Wall(Hit.GetComponent()) || Hit.ImpactNormal.ContainsNaN() ||
       FMath::Abs(Hit.ImpactNormal.Z)>.14) return false;
    const FVector N=Hit.ImpactNormal.GetSafeNormal2D();
    if(FVector::DotProduct(Intent,N)>-.5 || FVector::DotProduct(V,N)>75.) return false;
    // Adjacent modular panels are still one wall. Alternating faces work
    // without refuelling on a single vertical plane.
    if(Start>=0. && FVector::DotProduct(N,Normal)>.65) return false;
    const FVector Side=FVector::CrossProduct(Z,-N);
    FVector Hands[2];
    for(int32 I=0;I<2;++I)
    {
        const FVector Base=O+Side*(I?17.:-17.)+Z*(I?31.:39.);
        FHitResult Palm;
        if(!P.GetWorld()->LineTraceSingleByChannel(Palm,Base,Base-N*(Radius+41.),ECC_Visibility,Q) ||
           !Palm.IsValidBlockingHit() || Palm.GetComponent()!=Hit.GetComponent() ||
           FVector::DotProduct(Palm.ImpactNormal,N)<.96) return false;
        Hands[I]=Palm.ImpactPoint+N*4.;
    }
    const double Tier=(EBMProgression::ClampLevel(P.Level(EEBMSkill::Elasticity))-1.)/999.;
    const double Along=FMath::Clamp(FVector::DotProduct(V,Side)*.72,-430.,430.);
    const double Out=585.+Tier*350.+FMath::Clamp(-FVector::DotProduct(V,N)*.17,0.,185.);
    const FVector Kick=N*Out+Side*Along+Z*(885.+Tier*510.);
    // Check the initial escape at full size. Everything beyond that still
    // belongs to CharacterMovement including ceiling, slide and floor.
    const auto Capsule=FCollisionShape::MakeCapsule(float(Radius),float(Half));
    if(P.GetWorld()->SweepTestByChannel(O,O+Kick*.095,FQuat::Identity,Channel,Capsule,Q,R))
        return false;
    Centre=O;
    Support=Hit.GetComponent();
    Normal=N;
    Contact[0]=Hands[0];
    Contact[1]=Hands[1];
    Start=Time;
    bBuffered=false;
    P.LaunchCharacter(Kick,true,true);
    return true;
}

bool FSpring::Sample(AEBMCharacter& P,USkeletalMeshComponent& Mesh,EBMCoilReach::FFrame& Out) const
{
    if(!Enabled() || Start<0. || !Wall(Support.Get()) || !FallingFree(P) ||
       P.GetMesh()!=&Mesh) return false;
    const double T=P.GetWorld()->GetTimeSeconds()-Start;
    const FVector O=P.GetActorLocation(),Z=FVector::UpVector;
    const FTransform X=Mesh.GetComponentTransform();
    if(!FMath::IsFinite(T) || T<0. || T>.31 || X.ContainsNaN() ||
       X.GetScale3D().GetMin()<=0. || FVector::DistSquared(O,Centre)>550.*550.) return false;
    const FVector Side=FVector::CrossProduct(Z,-Normal);
    const double Press=1.-Ease(T/.09),Release=Ease(T/.14)*(1.-Ease((T-.14)/.17));
    EBMCoilReach::FFrame Pose;
    Pose.Up=X.InverseTransformVectorNoScale(Z);
    Pose.Ahead=X.InverseTransformVectorNoScale(-Normal);
    Pose.Side=X.InverseTransformVectorNoScale(Side);
    Pose.Aim=Pose.Ahead;
    Pose.Lean=.28*Press-.21*Release;
    Pose.Length=1.-.24*Press+.25*Release;
    Pose.Trail=.57*Release;
    Pose.Stride=.49*Release;
    const double Grip=1.-Ease((T-.046)/.102);
    for(int32 I=0;I<2;++I)
    {
        const FVector A=O+Z*34.+Side*(I?17.:-17.);
        FVector B=Contact[I];
        if(Grip>0.)
        {
            FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSpringPalm),false,&P);
            FHitResult Block;
            if(P.GetWorld()->LineTraceSingleByChannel(Block,A,B,ECC_Visibility,Q))
                B=Block.bStartPenetrating?A:Block.ImpactPoint+Block.ImpactNormal*3.;
        }
        Pose.Wrist[I]=X.InverseTransformPosition(FMath::Lerp(A,B,Grip));
        Pose.Grip[I]=Grip;
    }
    Pose.Active=true;
    Out=Pose;
    return true;
}
}

