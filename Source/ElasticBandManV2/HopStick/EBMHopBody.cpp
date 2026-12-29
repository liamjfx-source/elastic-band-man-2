#include "EBMHopRide.h"

namespace EBMHop
{
bool FRide::Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Pose)
{
    auto* Move=H.GetCharacterMovement();
    auto* W=H.GetWorld();
    const auto X=Mesh->GetComponentTransform();
    if(X.ContainsNaN() || !X.GetScale3D().Equals(FVector::OneVector,.02)) return false;
    const double Now=W->GetTimeSeconds();
    const FVector Up=FVector::UpVector;
    const FVector Forward=H.GetActorForwardVector().GetSafeNormal2D();
    if(Forward.IsNearlyZero()) return false;
    FVector Tip=H.GetActorLocation()-Up*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Forward*11.;
    if(Move->IsMovingOnGround())
    {
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMHopTip),false,&H);
        if(!W->LineTraceSingleByChannel(Hit,Tip+Up*20.,Tip-Up*21.,ECC_Pawn,Query) ||
           !Hit.IsValidBlockingHit() || Hit.GetComponent()!=Move->CurrentFloor.HitResult.GetComponent() ||
           Hit.ImpactNormal.Z<.962 || FMath::Abs(Tip.Z-Hit.ImpactPoint.Z)>7.) return false;
        Tip=Hit.ImpactPoint+Up*.35;
        const double Charge=Pushed>=0.?FMath::Clamp((Now-Pushed)/ArmTime,0.,1.):0.;
        const double Cushion=bAir?.84:Next>Now?FMath::Min(1.,(Next-Now)/.11)*.84:0.;
        Squash=FMath::Max(Charge,Cushion);
    }
    else
    {
        const double Time=Now-Launched;
        if(!bAir || Time<0. || Time>1.55) return false;
        Squash=FMath::Clamp(1.-Time/.108,0.,1.);
    }
    const FVector Right=FVector::CrossProduct(Up,Forward);
    Tool=FTransform(Forward.Rotation(),Tip);
    Seat=Rest-Stroke*Squash;
    const double Tuck=Move->IsFalling()?FMath::Clamp(1.-FMath::Abs(H.GetVelocity().Z)/362.,0.,1.):0.;
    EBMCoilReach::FFrame Out;
    Out.Active=Out.HopMode=true;
    Out.Ahead=Out.Aim=X.InverseTransformVectorNoScale(Forward);
    Out.Up=X.InverseTransformVectorNoScale(Up);
    Out.Side=X.InverseTransformVectorNoScale(Right);
    Out.HopFold=FMath::Clamp(.54*Squash+.33*Tuck,0.,1.);
    for(int32 I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        Feet[I]=Tool.TransformPosition(FVector(-11.,12.*S,Seat+Tread));
        Palms[I]=Tool.TransformPosition(FVector(6.,BarHalf*S,Seat+GripZ));
        const FVector Reach=(Forward*.65-Up*.76).GetSafeNormal();
        Out.HopFoot[I]=X.InverseTransformPosition(Feet[I]);
        Out.HopSole[I]=(X.GetRotation().Inverse()*Tool.GetRotation()*Sole[I]).GetNormalized();
        Out.Wrist[I]=X.InverseTransformPosition(Palms[I]-Reach*Knuckle[I]);
        Out.WorkPalm[I]=(X.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(Reach,Right*S).ToQuat()).GetNormalized();
    }
    Pose=Out;
    Sample=GFrameCounter;
    return true;
}

bool FRide::Contact() const
{
    if(Sample!=GFrameCounter || !Mesh.IsValid() || !Asset.IsValid() ||
        Asset.Get()!=Mesh->GetSkeletalMeshAsset() || Tool.ContainsNaN()) return false;
    for(int32 I=0;I<2;++I)
    {
        const FVector Foot=Mesh->GetSocketLocation(I?TEXT("foot_r"):TEXT("foot_l"));
        const FVector Palm=Mesh->GetSocketLocation(I?TEXT("hand_r"):TEXT("hand_l"));
        const FVector Finger=Mesh->GetSocketLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        if(Foot.ContainsNaN() || Palm.ContainsNaN() || Finger.ContainsNaN() ||
           !Foot.Equals(Feet[I],3.3) || !FMath::Lerp(Palm,Finger,.72).Equals(Palms[I],3.65)) return false;
    }
    return true;
}
}

