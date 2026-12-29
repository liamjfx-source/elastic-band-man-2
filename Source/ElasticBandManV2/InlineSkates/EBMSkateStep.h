#pragma once
#include "EBMSkateClub.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "../EBMCoilAnim.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "CoreGlobals.h"

namespace EBMSkate
{
inline constexpr const TCHAR* Art[]={
    TEXT("Runner"),TEXT("Roller"),TEXT("Pin"),TEXT("Comet"),TEXT("Seaglass"),TEXT("Sunflower")
};
constexpr int32 PerFoot=9; // chassis, paint, four wheels, three earned pins
constexpr double Radius=3.45;
constexpr double Seat=12.8; // distance from wheel contact to ankle
constexpr double HubX[]={-7.75,-.39,6.97,14.33};

struct FBoot
{
    FQuat Neutral=FQuat::Identity;
    FVector Ankle=FVector::ZeroVector;
    FQuat Axis=FQuat::Identity;
    double Lift=0.,Angle=0.;
};

struct FRun
{
    TWeakObjectPtr<USkeletalMesh> Skin;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    FGuid Session;
    FBoot Boot[2];
    FVector Previous=FVector::ZeroVector,Front=FVector::ForwardVector;
    double Phase=0.,Power=0.,Tilt=0.,Partial=0.,ReadyAt=-1.;
    uint64 Prepared=MAX_uint64,Driven=MAX_uint64;
    bool bLinked=false;

    void Cool()
    {
        Prepared=Driven=MAX_uint64;
        bLinked=false;
        Phase=Power=Tilt=0.;
        ReadyAt=-1.;
        // Keep completed metres on the page. No time spent stowed counts.
    }

    bool Bind(AEBMCharacter& H,const UEBMJourney& Game)
    {
        auto* Mesh=H.GetMesh();
        auto* Asset=Mesh?Mesh->GetSkeletalMeshAsset():nullptr;
        if(!Asset || !UEBMCoilAnim::Find(H)) return false;
        if(Session==Game.Ticket().Session && Body.Get()==Mesh && Skin.Get()==Asset) return true;
        *this=FRun{};
        const auto& Ref=Asset->GetRefSkeleton();
        if(Ref.GetNum()!=47) return false;
        for(int32 S=0;S<2;++S)
        {
            const int32 Id=Ref.FindBoneIndex(S?TEXT("foot_r"):TEXT("foot_l"));
            if(Id<0) return false;
            FTransform Rest=Ref.GetRefBonePose()[Id];
            for(int32 P=Ref.GetParentIndex(Id);P!=INDEX_NONE;P=Ref.GetParentIndex(P))
                Rest*=Ref.GetRefBonePose()[P];
            if(Rest.ContainsNaN()) return false;
            // Same per-foot bind correction as the accepted ski kit.
            Boot[S].Neutral=(Mesh->GetRelativeTransform().GetRotation()*Rest.GetRotation()).GetNormalized().Inverse();
        }
        Skin=Asset;
        Body=Mesh;
        Session=Game.Ticket().Session;
        return true;
    }

    static bool Free(AEBMCharacter& H,UEBMJourney* Game)
    {
        const auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
        const auto* W=H.GetWorld();
        if(!W || W->bIsTearingDown || W->IsPaused() || !Game || !Equipped(H,*Game) ||
           !M || M->MovementMode!=MOVE_Walking || !M->CurrentFloor.IsWalkableFloor() ||
           M->CurrentFloor.HitResult.ImpactNormal.Z<.91 || H.bIsCrouched || M->bWantsToCrouch ||
           H.GetAttachParentActor() || H.bCharging || H.bGrappling || H.Bands<=0 ||
           H.IsHidden() || !H.GetActorEnableCollision() || H.IsPlayingRootMotion() ||
           !H.GetMesh() || !H.GetMesh()->IsVisible() || !H.GetCapsuleComponent() ||
           H.Target || !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() ||
           !AEBMController::CanFreeSwing(H)) return false;
        const auto* Floor=M->CurrentFloor.HitResult.GetComponent();
        return Floor && Floor->GetMobility()==EComponentMobility::Static && !Floor->IsSimulatingPhysics() &&
            (H.BandShot.At<0. || W->GetTimeSeconds()-H.BandShot.At>.54);
    }

    // Check a short run of supporting surface including both end axles.
    // Refuse a stair lip or drop-off. CharacterMovement still owns the step.
    static bool Plant(AEBMCharacter& H,const FVector& Probe,const FVector& Heading,double Lift,FBoot& To)
    {
        const FVector Up=FVector::UpVector;
        auto* M=H.GetCharacterMovement();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMWheelGround),false,&H);
        auto Ray=[&](const FVector& Point,FHitResult& Hit)
        {
            return H.GetWorld()->LineTraceSingleByChannel(Hit,Point+Up*27.,Point-Up*24.,ECC_Pawn,Q) &&
                Hit.IsValidBlockingHit() && Hit.GetComponent() && M->IsWalkable(Hit) &&
                Hit.GetComponent()->GetMobility()==EComponentMobility::Static &&
                Hit.ImpactNormal.Z>=.91 && !Hit.GetComponent()->IsSimulatingPhysics();
        };
        FHitResult Centre;
        if(!Ray(Probe,Centre)) return false;
        const FVector N=Centre.ImpactNormal;
        const FVector Along=FVector::VectorPlaneProject(Heading,N).GetSafeNormal();
        if(Along.IsNearlyZero()) return false;
        for(double D:{HubX[0],HubX[3]})
        {
            const FVector Wanted=Centre.ImpactPoint+Along*D;
            FHitResult Ground;
            if(!Ray(Wanted,Ground) || !Ground.ImpactPoint.Equals(Wanted,2.2) ||
               FVector::DotProduct(N,Ground.ImpactNormal)<.981) return false;
        }
        To.Lift=Lift;
        To.Axis=FRotationMatrix::MakeFromXZ(Along,N).ToQuat();
        To.Ankle=Centre.ImpactPoint+N*(Seat+.48)+Up*Lift;
        return To.Axis.IsNormalized() && !To.Ankle.ContainsNaN();
    }

    bool Step(AEBMCharacter& H,EBMCoilReach::FFrame& Out)
    {
        auto* Mesh=H.GetMesh();
        const auto X=Mesh->GetComponentTransform();
        if(X.ContainsNaN() || X.GetScale3D().GetMin()<=.001) return false;
        const FVector Z=FVector::UpVector;
        const FVector V=H.GetVelocity();
        const FVector O=H.GetActorLocation();
        if(V.ContainsNaN() || O.ContainsNaN()) return false;
        const double Dt=FMath::Clamp(double(H.GetWorld()->GetDeltaSeconds()),0.,.08);
        const double Speed=V.Size2D();
        const FVector Facing=H.GetActorForwardVector().GetSafeNormal2D();
        const FVector Ahead=Speed>32.?V.GetSafeNormal2D():Facing;
        const FVector Side=FVector::CrossProduct(Z,Ahead);
        if(Ahead.IsNearlyZero() || Side.IsNearlyZero()) return false;
        const FVector Foot=O-Z*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const double Fast=FMath::Clamp((Speed-21.)/880.,0.,1.);
        Power=FMath::FInterpTo(Power,Fast,Dt,9.);
        const double Bank=bLinked?FMath::Clamp(FVector::CrossProduct(Front,Ahead).Z/FMath::Max(Dt,.008)*.081,-.27,.27):0.;
        Tilt=FMath::FInterpTo(Tilt,Bank*Power,Dt,8.);
        Front=Ahead;
        const double Span=bLinked?FVector::Dist2D(O,Previous):0.;
        if(Span>Dt*1700.+30.) return false;
        // Phase comes from actual travel. The returning foot lifts while
        // its partner pushes diagonally outwards on the other half-cycle.
        Phase=FMath::Fmod(Phase+Span*(2.*UE_DOUBLE_PI)/(272.+Power*373.),2.*UE_DOUBLE_PI);
        const double Drive=FMath::Sin(Phase)*Power;
        FVector Ground=FVector::ZeroVector;
        for(int32 S=0;S<2;++S)
        {
            const double Sign=S?1.:-1.;
            const double Wave=Drive*Sign;
            const double Recover=FMath::Max(0.,FMath::Cos(Phase)*Sign)*Power;
            const double Lift=10.5*Recover*Recover;
            const double Push=FMath::Max(0.,-Wave);
            const double Spread=12.8+11.2*Push+2.5*Power;
            const FVector Probe=Foot+Ahead*(18.*Wave+3.1*Sign)+Side*(Spread*Sign-2.3*Drive);
            const FVector Toe=(Ahead+Side*(.046+Push*.263)*Sign).GetSafeNormal();
            auto& B=Boot[S];
            if(!Plant(H,Probe,Toe,Lift,B)) return false;
            Ground+=B.Ankle-Z*Lift;
            // Frame of the sole -> anatomical foot -> component space.
            Out.SkateFoot[S]=X.InverseTransformPosition(B.Ankle);
            Out.SkateSole[S]=(X.GetRotation().Inverse()*B.Axis*B.Neutral.Inverse()).GetNormalized();
        }
        if(FMath::Abs(Boot[0].Ankle.Z-Boot[1].Ankle.Z)>26.) return false;
        Out.SkatePivot=X.InverseTransformPosition(Ground*.5);
        Out.Up=X.InverseTransformVectorNoScale(Z);
        Out.Side=X.InverseTransformVectorNoScale(Side);
        Out.Ahead=X.InverseTransformVectorNoScale(Ahead);
        Out.Lean=.068+.42*Power;
        Out.Turn=Tilt;
        Out.Stride=Drive;
        Out.SkateSpeed=Power;
        Out.Active=Out.SkateMode=true;
        Prepared=GFrameCounter;
        return true;
    }
};
}
