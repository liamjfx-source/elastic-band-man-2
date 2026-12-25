#include "EBMStreetRide.h"

namespace EBMStreetRide
{
namespace Track
{
static bool Solid(UEBMPingMovement& Move,const FHitResult& Ground)
{
    auto* C=Ground.GetComponent();
    return Ground.IsValidBlockingHit() && C && C->GetMobility()==EComponentMobility::Static &&
        !C->IsSimulatingPhysics() && Move.IsWalkable(Ground) && Ground.ImpactNormal.Z>.885;
}

}

bool FRider::Bind(AEBMCharacter& H,UEBMJourney& Game,int32 Which)
{
    auto* Body=H.GetMesh();
    auto* Skin=Body?Body->GetSkeletalMeshAsset():nullptr;
    if(!Skin || !UEBMCoilAnim::Find(H) || !Game.Ticket().Session.IsValid()) return false;
    EBMCoilReach::FRig Rig;
    if(!Rig.Bind(Skin) || !Rig.Hands) return false;
    const auto& Ref=Skin->GetRefSkeleton();
    for(int32 I=0;I<2;++I)
    {
        const int32 Middle=Ref.FindBoneIndex(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        const int32 Foot=Ref.FindBoneIndex(I?TEXT("foot_r"):TEXT("foot_l"));
        if(Middle<0 || Foot<0) return false;
        FTransform Bone=Ref.GetRefBonePose()[Foot];
        for(int32 P=Ref.GetParentIndex(Foot);P!=INDEX_NONE;P=Ref.GetParentIndex(P)) Bone*=Ref.GetRefBonePose()[P];
        Sole[I]=(Body->GetRelativeTransform().GetRotation()*Bone.GetRotation()).GetNormalized();
        Knuckle[I]=Ref.GetRefBonePose()[Middle].GetTranslation().Size()*.72;
        if(!Sole[I].IsNormalized() || !FMath::IsFinite(Knuckle[I]) || Knuckle[I]<.05 || Knuckle[I]>26.) return false;
    }
    Type=Which;
    Session=Game.Ticket().Session;
    Mesh=Body;
    Asset=Skin;
    return true;
}

bool FRider::Free(AEBMCharacter& H,const UEBMJourney* Game) const
{
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    auto* W=H.GetWorld();
    auto* PC=Cast<AEBMController>(H.GetController());
    if(!Game || !Game->Writable() || Session!=Game->Ticket().Session || !Owns(H,*Game,Type) ||
       UEBMRideClub::Other(H) || !W || W->bIsTearingDown || W->IsPaused() ||
       H.GetNetMode()!=NM_Standalone || !H.HasAuthority() || !PC || !PC->IsLocalController() ||
       PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() || !AEBMController::CanFreeSwing(H) ||
       !M || M->InPing() || H.bIsCrouched || M->bWantsToCrouch || H.bCharging || H.bGrappling ||
       H.ReachHand.Active() || H.Swing.Active() || H.IsPlayingRootMotion() || !H.GetCapsuleComponent() ||
       !Mesh.IsValid() || !Asset.IsValid() || H.GetMesh()!=Mesh.Get() || Mesh->GetSkeletalMeshAsset()!=Asset.Get() ||
       H.Bands<=0 || H.IsHidden() || !H.GetActorEnableCollision() || !Mesh->IsVisible() || H.GetAttachParentActor() ||
       H.Target || !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() ||
       (H.BandShot.At>=0. && W->GetTimeSeconds()-H.BandShot.At<=.54)) return false;
    return M->MovementMode==MOVE_Walking && M->CurrentFloor.IsWalkableFloor() &&
        Track::Solid(*M,M->CurrentFloor.HitResult) &&
        M->CurrentFloor.HitResult.ImpactNormal.Z>=(Type==Mountain?.89:.957);
}

void FRider::BreakLine()
{
    First=0;
    FirstAt=-1.;
    Arc=Distance=0.;
    Bearing=FVector::ZeroVector;
}

void FRider::Interrupt()
{
    Sample=Driven=MAX_uint64;
    Linked=At=-1.;
    Turn=Drive=0.;
    BreakLine();
}

bool FRider::Prepare(AEBMCharacter& H,EBMCoilReach::FFrame& Pose)
{
    const auto X=Mesh->GetComponentTransform();
    if(X.ContainsNaN() || !X.GetScale3D().Equals(FVector::OneVector,.02))return false;
    const auto& S=Kits[Type];
    auto& Move=*CastChecked<UEBMPingMovement>(H.GetCharacterMovement());
    auto& World=*H.GetWorld();
    const FVector V=Move.Velocity;
    if(V.ContainsNaN() || V.Size2D()>1350.)return false;
    const double Now=World.GetTimeSeconds();
    const double Dt=At<0.?0.:Now-At;
    if(Dt<0. || Dt>.14)return false;
    const FVector Up=FVector::UpVector;
    const FVector FloorN=Move.CurrentFloor.HitResult.ImpactNormal;
    const FVector Base=H.GetActorLocation()-Up*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Heading=V.Size2D()>60.?V.GetSafeNormal2D():H.GetActorForwardVector().GetSafeNormal2D();
    const FVector Along=FVector::VectorPlaneProject(Heading,FloorN).GetSafeNormal();
    if(Base.ContainsNaN() || Along.IsNearlyZero())return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMStreetRide),false,&H);
    FVector FeetOnRoad[2];
    for(int32 I=0;I<2;++I)
    {
        const FVector Spot=Base+Along*((I?1.:-1.)*S.Axle);
        FHitResult Hit;
        if(!World.LineTraceSingleByChannel(Hit,Spot+Up*24.,Spot-Up*26.,ECC_Pawn,Q) ||
            !Track::Solid(Move,Hit) || FMath::Abs(Hit.ImpactPoint.Z-Spot.Z)>9. ||
            FVector::DotProduct(Hit.ImpactNormal,FloorN)<.975)return false;
        FeetOnRoad[I]=Hit.ImpactPoint;
    }
    const FVector Mid=.5*(FeetOnRoad[0]+FeetOnRoad[1]);
    const FVector Forward=(FeetOnRoad[1]-FeetOnRoad[0]).GetSafeNormal();
    if(Forward.IsNearlyZero() || FMath::Abs(Mid.Z-Base.Z)>6.)return false;
    const FQuat Axis=FRotationMatrix::MakeFromXZ(Forward,FloorN).ToQuat();
    const FVector N=Axis.GetAxisZ();
    // Neither wheel nor the long bike frame is a collision proxy. Withhold a
    // presentation extending beyond the capsule into a blocker or a step.
    const double Tall=Type==Board?13.:Type==Scooter?29.:61.;
    const FVector Bounds(S.Axle+S.Radius+2.,Type>=BMX?18.:14.,Tall*.5);
    const auto Shell=FCollisionShape::MakeBox(Bounds);
    if(World.OverlapBlockingTestByChannel(Mid+N*(Tall*.5+3.),Axis,ECC_Pawn,Shell,Q)) return false;
    Frame=FTransform(Axis,Mid+N*.3);
    const double Travel=At<0.?0.:FVector::Dist(Centre,Mid);
    if(!FMath::IsFinite(Travel) || Travel>Dt*1410.+13.)return false;
    const FVector Thrust=Move.GetCurrentAcceleration().GetSafeNormal2D();
    const bool Pump=!Thrust.IsNearlyZero() && V.Size2D()>22. && FVector::DotProduct(Heading,Thrust)>.1;
    const double Aim=FMath::Clamp(FVector::DotProduct(Thrust,Axis.GetAxisY())*1.95,-1.,1.);
    Turn+=(Aim-Turn)*FMath::Min(1.,Dt*10.);
    Drive+=((Pump?1.:0.)-Drive)*FMath::Min(1.,Dt*12.);
    Fork=FQuat(Up,Turn*(Type==Board?.18:Type==BMX?.39:.28));
    Wheel=FMath::Fmod(Wheel+Travel/S.Radius,2.*UE_DOUBLE_PI);
    Cycle=FMath::Fmod(Cycle+FMath::Min(Travel/S.Gear,Dt*(Type>=BMX?2.30:1.88))*2.*UE_DOUBLE_PI*Drive,2.*UE_DOUBLE_PI);
    Centre=Mid;
    At=Now;

    EBMCoilReach::FFrame Out;
    Out.Active=Out.ClubRide=true;
    Out.ClubDeck=Type==Board;
    Out.ClubBike=Type>=BMX;
    Out.Ahead=Out.Aim=X.InverseTransformVectorNoScale(Forward);
    Out.Side=X.InverseTransformVectorNoScale(Axis.GetAxisY());
    Out.Up=X.InverseTransformVectorNoScale(N);
    Out.ClubLean=Turn;
    Out.ClubStroke=FMath::Sin(Cycle)*Drive;
    const FVector Seat(S.SeatX,0.,S.Saddle+9.+1.7*Drive*FMath::Cos(2.*Cycle));
    Out.ClubSeat=X.InverseTransformPosition(Frame.TransformPosition(Seat));
    for(int32 I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        FVector Foot;
        double Yaw=0.;
        if(Type<BMX)
        {
            const bool Deck=Type==Board;
            const FVector Rest=I?FVector(Deck?-22.:-18.,Deck?-4.:4.,Deck?17.7:20.):
                FVector(Deck?21.:7.,Deck?-4.:-3.,Deck?17.7:20.);
            const FVector Kick(-9.+27.*FMath::Cos(Cycle),21.,8.55+19.*FMath::Max(0.,-FMath::Sin(Cycle)));
            const double Step=I?Drive:0.;
            Foot=FMath::Lerp(Rest,Kick,Step);
            // Lift over the edge when putting the pushing foot back.
            Foot.Z+=4.*Step*(1.-Step)*10.;
            Yaw=(Deck?(I?1.33:.93):(I?.25:0.))*(1.-Step);
        }
        else
        {
            const FVector Crank(-5.,0.,S.CrankZ);
            Pedals[I]=Crank+FQuat(FVector::RightVector,Cycle).RotateVector(FVector(-Side*Throw,Side*15.,0.));
            Foot=Pedals[I]+FVector(-6.,0.,9.1);
        }
        Feet[I]=Frame.TransformPosition(Foot);
        Out.ClubFoot[I]=X.InverseTransformPosition(Feet[I]);
        Out.ClubSole[I]=(X.GetRotation().Inverse()*Axis*FQuat(Up,Yaw)*Sole[I]).GetNormalized();
        if(Type==Board) continue;
        const FVector Grip=FVector(S.Axle,0.,0.)+Fork.RotateVector(FVector(S.GripX-S.Axle,Side*S.GripY,S.GripZ));
        Hands[I]=Frame.TransformPosition(Grip);
        const FVector Reach=Axis.RotateVector(FVector(.74,0.,-.67).GetSafeNormal());
        const FVector GripAxis=Axis.RotateVector(Fork.RotateVector(FVector::RightVector))*Side;
        Out.Wrist[I]=X.InverseTransformPosition(Hands[I]-Reach*Knuckle[I]);
        Out.WorkPalm[I]=(X.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(Reach,GripAxis).ToQuat()).GetNormalized();
    }
    Pose=Out;
    Sample=GFrameCounter;
    return true;
}

bool FRider::Contact() const
{
    if(Sample!=GFrameCounter || !Mesh.IsValid() || !Asset.IsValid() ||
        Asset.Get()!=Mesh->GetSkeletalMeshAsset() || Frame.ContainsNaN())return false;
    for(int32 I=0;I<2;++I)
    {
        const FVector Foot=Mesh->GetSocketLocation(I?TEXT("foot_r"):TEXT("foot_l"));
        if(Foot.ContainsNaN() || !Foot.Equals(Feet[I],3.4))return false;
        if(Type==Board) continue;
        const FVector Palm=Mesh->GetSocketLocation(I?TEXT("hand_r"):TEXT("hand_l"));
        const FVector Finger=Mesh->GetSocketLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        if(Palm.ContainsNaN() || Finger.ContainsNaN() || !FMath::Lerp(Palm,Finger,.72).Equals(Hands[I],3.65))return false;
    }
    return true;
}
void FRider::Judge(AEBMCharacter& H,float Dt)
{
    const double Now=H.GetWorld()->GetTimeSeconds();
    const FVector Here=H.GetActorLocation();
    const FVector Step=Here-Last;
    Last=Here;
    const double Length=Step.Size2D();
    const auto V=H.GetVelocity();
    const auto Push=H.GetCharacterMovement()->GetCurrentAcceleration();
    const auto* Game=UEBMJourney::Find(H);
    if(!Game || Game->Get(Page,Gates(Type))>=Finals){BreakLine();return;}
    if(Driven!=GFrameCounter || Linked<0. || Now-Linked>.15 || Now<Linked ||
       !FMath::IsFinite(Length) || Length<100.*Dt || Length>Kits[Type].Top*Dt+4. ||
       FMath::Abs(Step.Z)>Length*.54+3. || V.Size2D()<132. || Push.SizeSquared2D()<80. ||
       FVector::DotProduct(V.GetSafeNormal2D(),Step.GetSafeNormal2D())<.84 ||
       (First!=0 && Now-FirstAt>6.))
    {
        BreakLine();
        return;
    }
    const FVector Vector=Step.GetSafeNormal2D();
    if(Bearing.IsNearlyZero()){Bearing=Vector;return;}
    const double Angle=FMath::Atan2(FVector::CrossProduct(Bearing,Vector).Z,FVector::DotProduct(Bearing,Vector));
    Bearing=Vector;
    if(FMath::Abs(Angle)>.46){BreakLine();return;}
    if(Arc*Angle<0. && FMath::Abs(Angle)>.032)Arc=Distance=0.;
    Arc+=Angle;
    Distance+=Length;
    if(FMath::Abs(Arc)<.68 || Distance<245.)return;
    const int32 Sign=Arc<0.?-1:1;
    Arc=Distance=0.;
    if(!First)
    {
        First=Sign;
        FirstAt=Now;
        H.Notify(First>0?TEXT("Nice bend! Now curve left."):TEXT("Nice bend! Now curve right."));
        return;
    }
    if(Sign==First)return;
    Award(H,Type);
    BreakLine();
}
}
