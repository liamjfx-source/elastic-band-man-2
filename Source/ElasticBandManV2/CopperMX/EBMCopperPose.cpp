#include "EBMCopperMeet.h"

namespace EBMCopper
{
bool FMeet::Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Out)
{
    if(!Free(H))return false;
    auto* M=H.GetCharacterMovement();
    const bool Air=M->IsFalling();
    const FVector V=M->Velocity,Here=H.GetActorLocation(),Up=FVector::UpVector;
    const double Now=H.GetWorld()->GetTimeSeconds();
    const double Dt=PoseAt>=0.?Now-PoseAt:0.;
    const auto X=Mesh->GetComponentTransform();
    if(Dt<0. || Dt>.17 || X.ContainsNaN() || V.ContainsNaN() || Here.ContainsNaN() ||
       !X.GetScale3D().Equals(FVector::OneVector,.02))return false;
    FPoint Road;
    if(!Track.Project(Here,Road))return false;
    const double Speed=V.Size2D();
    const FVector Travel=Speed>64.?V.GetSafeNormal2D():Road.F;
    const FVector Base=Here-Up*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const double Steer=FVector::DotProduct(M->GetCurrentAcceleration().GetSafeNormal2D(),
        FVector::CrossProduct(Up,Travel));
    Turn+=(FMath::Clamp(Steer*1.8,-1.,1.)-Turn)*FMath::Min(1.,Dt*11.);
    const FVector Y=FVector::CrossProduct(Up,Travel);
    FVector WheelCentres[2];
    FVector Normal=Up;
    FQuat Axis;
    FVector Centre;
    if(!Air)
    {
        const FVector Along=FVector::VectorPlaneProject(Travel,M->CurrentFloor.HitResult.ImpactNormal).GetSafeNormal();
        if(Along.IsNearlyZero())return false;
        FVector Sum=FVector::ZeroVector;
        for(int32 I=0;I<2;++I)
        {
            FHitResult Ground;
            const FVector P=Base+Along*((I?.5:-.5)*WheelBase);
            if(!Surface(*H.GetWorld(),P,55.,59.,&H,Ground) || FMath::Abs(P.Z-Ground.ImpactPoint.Z)>39.)return false;
            WheelCentres[I]=Ground.ImpactPoint+Ground.ImpactNormal*Tyre;
            Sum+=Ground.ImpactNormal;
        }
        const FVector End=WheelCentres[1]-WheelCentres[0];
        if(End.Size()<76. || End.Size()>166.)return false;
        Normal=Sum.GetSafeNormal();
        Axis=FRotationMatrix::MakeFromXZ(End,Normal).ToQuat();
        const double Seconds=Now-Landing;
        const double Squat=(Airborne>=0.)?6.:Landing>0. && Seconds>=0. && Seconds<.28?
            6.*FMath::Square(1.-Seconds/.28):0.;
        Centre=(WheelCentres[0]+WheelCentres[1])*.5-Axis.GetAxisZ()*(Tyre+Squat);
        const auto Guard=FCollisionShape::MakeBox(FVector(84.,18.,24.));
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMCopperSeat),false,&H);
        if(H.GetWorld()->OverlapBlockingTestByChannel(Centre+Axis.GetAxisZ()*53.,Axis,ECC_Pawn,Guard,Q))return false;
    }
    else
    {
        const double Pitch=FMath::Clamp(FMath::Atan2(V.Z,FMath::Max(1.,Speed)),-.34,.43);
        Axis=FRotationMatrix::MakeFromXY(Travel*FMath::Cos(Pitch)+Up*FMath::Sin(Pitch),Y).ToQuat();
        Centre=Base;
        for(int32 I=0;I<2;++I)WheelCentres[I]=Base+Axis.RotateVector(FVector((I?.5:-.5)*WheelBase,0.,Tyre));
    }
    if(Axis.ContainsNaN() || Centre.ContainsNaN())return false;
    const double Motion=FVector::Dist(Here,Previous);
    if(PoseAt>=0. && Motion>Dt*2200.+15.)return false;
    Angle=FMath::Fmod(Angle+Motion/Tyre,2.*UE_DOUBLE_PI);
    Previous=Here;
    PoseAt=Now;
    Chassis=FTransform(Axis,Centre);
    Steering=FQuat(Up,Turn*.265);
    for(int32 I=0;I<2;++I)Wheel[I]=Chassis.InverseTransformPosition(WheelCentres[I]);

    EBMCoilReach::FFrame Frame;
    Frame.Active=Frame.ClubRide=Frame.ClubBike=true;
    Frame.Ahead=Frame.Aim=X.InverseTransformVectorNoScale(Axis.GetAxisX());
    Frame.Side=X.InverseTransformVectorNoScale(Axis.GetAxisY());
    Frame.Up=X.InverseTransformVectorNoScale(Axis.GetAxisZ());
    Frame.ClubLean=Turn;
    const double Lift=Air?9.:FMath::Clamp((Speed-600.)/140.,0.,6.);
    Frame.ClubSeat=X.InverseTransformPosition(Chassis.TransformPosition(FVector(-16.+Lift*.38,Turn*4.,92.+Lift)));
    for(int32 I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        Feet[I]=Chassis.TransformPosition(FVector(-13.,Side*18.,37.5));
        const FVector Hand=FVector(62.,0.,0.)+Steering.RotateVector(FVector(-22.,Side*27.,108.));
        Grip[I]=Chassis.TransformPosition(Hand);
        const FVector Reach=Axis.RotateVector(FVector(.68,0.,-.73).GetSafeNormal());
        const FVector Across=Axis.RotateVector(Steering.RotateVector(FVector(0.,Side,0.)));
        Frame.ClubFoot[I]=X.InverseTransformPosition(Feet[I]);
        Frame.ClubSole[I]=(X.GetRotation().Inverse()*Axis*Soles[I]).GetNormalized();
        Frame.Wrist[I]=X.InverseTransformPosition(Grip[I]-Reach*Knuckle[I]);
        Frame.WorkPalm[I]=(X.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(Reach,Across).ToQuat()).GetNormalized();
    }
    Sample=GFrameCounter;
    Out=Frame;
    return true;
}

bool FMeet::Contact() const
{
    if(!Mesh.IsValid() || !Skin.IsValid() || Mesh->GetSkeletalMeshAsset()!=Skin.Get() || Sample!=GFrameCounter)return false;
    for(int32 I=0;I<2;++I)
    {
        const FVector Foot=Mesh->GetSocketLocation(I?TEXT("foot_r"):TEXT("foot_l"));
        const FVector Wrist=Mesh->GetSocketLocation(I?TEXT("hand_r"):TEXT("hand_l"));
        const FVector Finger=Mesh->GetSocketLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        if(Foot.ContainsNaN() || Wrist.ContainsNaN() || Finger.ContainsNaN() || !Foot.Equals(Feet[I],3.4) ||
            !FMath::Lerp(Wrist,Finger,.72).Equals(Grip[I],3.7))return false;
    }
    return true;
}
}
