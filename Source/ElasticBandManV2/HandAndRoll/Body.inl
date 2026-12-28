// Include ONCE in EBMWorld.cpp, at file scope after the same headers as
// #135 CanFreeSwing. Its existing body is retained as OnFootBody.
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMHandAndRoll
{
static bool CanPose(AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    auto* Mesh=H.GetMesh();
    auto* Asset=Mesh?Mesh->GetSkeletalMeshAsset():nullptr;
    auto* M=H.GetCharacterMovement();
    if(!W || W->GetNetMode()!=NM_Standalone || W->IsPaused() ||
        !IsValid(Asset) || !IsValid(M) || !M->IsMovingOnGround() ||
        !H.IsActorTickEnabled() || H.IsHidden() || !H.GetActorEnableCollision() ||
        !Mesh->IsVisible() || H.bGrappling || H.Swing.Active() || H.bCharging ||
        H.Bands<=0 || H.PendingSpecial.IsValid() || H.IsPlayingRootMotion() ||
        !UEBMCoilAnim::Find(H) || Asset->GetRefSkeleton().GetNum()!=47) return false;
    if(IsValid(H.Target.Get()) && !H.Target->bDepleted && H.Target->HP>0) return false;
    static const bool NoRig=FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose"));
    const double At=H.BandShot.At;
    return !NoRig && (At<0. || W->GetTimeSeconds()-At>=.54);
}
}

bool AEBMController::CanFreeSwing(AEBMCharacter& H)
{
    return !H.CoilRoll.Busy() && !H.ReachHand.Active() && OnFootBody(H);
}

bool AEBMController::CanReach(AEBMCharacter& H)
{
    return EBMReach::FHand::Enabled() && !H.CoilRoll.Busy() && !H.bIsCrouched &&
        UnifiedStretchEnabled() && OnFootBody(H) && EBMHandAndRoll::CanPose(H);
}

bool AEBMController::StandForAction(AEBMCharacter& H)
{
    H.ReachHand.Cancel();
    if(!H.CoilRoll.Busy() || H.CoilRoll.Leave(H)) return true;
    // CharacterMovement's UnCrouch tests the full-height capsule. Never
    // change collision, reposition the pawn ourselves or reduce its radius.
    auto* M=H.GetCharacterMovement();
    if(M && M->IsMovingOnGround() && H.bIsCrouched && !M->bWantsToCrouch &&
       !H.GetAttachParentActor() && H.GetActorEnableCollision())
    {
        M->UnCrouch(false);
        if(H.CoilRoll.Leave(H)) return true;
    }
    H.Notify(TEXT("Keep moving or roll back out. Stand in the open to do that."));
    return false;
}

void AEBMController::ReadCoilRoll(AEBMCharacter& H,bool Run,bool Free)
{
    if(!EBMCoilRoll::FRoll::Enabled()) return;
    H.CoilRoll.Step(H,Run,Free && UnifiedStretchEnabled() && !H.ReachHand.Active() &&
        OnFootBody(H) && EBMHandAndRoll::CanPose(H));
}

