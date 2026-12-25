#include "EBMHopRide.h"

namespace EBMHop
{
namespace Track
{
static bool Solid(UEBMPingMovement& Move,const FHitResult& Ground)
{
    auto* C=Ground.GetComponent();
    return Ground.IsValidBlockingHit() && C && C->GetMobility()==EComponentMobility::Static &&
        !C->IsSimulatingPhysics() && Move.IsWalkable(Ground) && Ground.ImpactNormal.Z>.962;
}

static bool Clear(AEBMCharacter& H,UEBMPingMovement& Move,double Up)
{
    const FVector V=Move.Velocity;
    const FVector Start=H.GetActorLocation(),Z=FVector::UpVector;
    const double Gravity=-double(Move.GetGravityZ());
    if(!FMath::IsFinite(Gravity) || Gravity<630. || Gravity>1800. ||
       V.ContainsNaN() || Start.ContainsNaN() || FMath::Abs(V.Z)>5.) return false;
    const double Duration=2.*Up/Gravity;
    const FVector Flat(V.X,V.Y,0.);
    const auto* Capsule=H.GetCapsuleComponent();
    const double Radius=Capsule->GetScaledCapsuleRadius();
    const double Half=Capsule->GetScaledCapsuleHalfHeight();
    if(Radius<20. || Half<Radius+24. || Duration<.4 || Duration>1.42) return false;
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius+2.),float(Half));
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPogoRoute),false,&H);
    UWorld* W=H.GetWorld();
    // The preview is only an admission check. Air steering and CharacterMovement
    // continue to determine the actual path, contact and final floor.
    const FVector End=Start+Flat*Duration;
    FHitResult Ground;
    if(!W->SweepSingleByChannel(Ground,End+Z*73.,End-Z*62.,FQuat::Identity,ECC_Pawn,Shape,Q) ||
       !Solid(Move,Ground) || FMath::Abs(Ground.Location.Z-Start.Z)>38.) return false;
    FVector A=Start+Z*2.;
    for(int32 I=1;I<=8;++I)
    {
        const double T=Duration*I/8.;
        const FVector B=I==8?Ground.Location+Z*4.:Start+Flat*T+Z*(Up*T-.5*Gravity*T*T+2.);
        if(W->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Shape,Q)) return false;
        A=B;
    }
    for(const double K:{-.78,0.,.78})
    {
        const FVector P=Ground.Location+Flat.GetSafeNormal()*K*Radius;
        FHitResult Edge;
        if(!W->LineTraceSingleByChannel(Edge,P-Z*(Half-35.),P-Z*(Half+24.),ECC_Pawn,Q) ||
           !Solid(Move,Edge) || FMath::Abs(Edge.ImpactPoint.Z-Ground.ImpactPoint.Z)>13.) return false;
    }
    return true;
}
}

bool FRide::Bind(AEBMCharacter& H,UEBMJourney& Game)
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
    Session=Game.Ticket().Session;
    Mesh=Body;
    Asset=Skin;
    return true;
}

bool FRide::Free(AEBMCharacter& H,const UEBMJourney* Game) const
{
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    auto* W=H.GetWorld();
    auto* PC=Cast<AEBMController>(H.GetController());
    if(!Game || !Game->Writable() || Session!=Game->Ticket().Session || !Owns(H,*Game) ||
       Game->Get(TEXT("skateclub"),TEXT("wear")) || !W || W->bIsTearingDown || W->IsPaused() ||
       H.GetNetMode()!=NM_Standalone || !H.HasAuthority() || !PC || !PC->IsLocalController() ||
       PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() || !AEBMController::CanFreeSwing(H) ||
       !M || M->InPing() || H.bIsCrouched || M->bWantsToCrouch || H.bCharging || H.bGrappling ||
       H.ReachHand.Active() || H.Swing.Active() || H.IsPlayingRootMotion() || !H.GetCapsuleComponent() ||
       !Mesh.IsValid() || !Asset.IsValid() || H.GetMesh()!=Mesh.Get() || Mesh->GetSkeletalMeshAsset()!=Asset.Get() ||
       H.Bands<=0 || H.IsHidden() || !H.GetActorEnableCollision() || !Mesh->IsVisible() || H.GetAttachParentActor() ||
       H.Target || !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() ||
       (H.BandShot.At>=0. && W->GetTimeSeconds()-H.BandShot.At<=.54)) return false;
    if(M->IsFalling()) return bAir;
    return M->MovementMode==MOVE_Walking && M->CurrentFloor.IsWalkableFloor() &&
        Track::Solid(*M,M->CurrentFloor.HitResult);
}

void FRide::Interrupt()
{
    Sample=MAX_uint64;
    LastLinked=Pushed=Launched=-1.;
    bAir=bRisen=bDown=false;
    Height=Squash=0.;
}

// Called by the sole PhysWalking owner after the normal controller and
// movement gates. No release on the frame of the first unverified pose.
bool FRide::Permit(AEBMCharacter& H,const FVector& Accel,double& SpeedZ)
{
    const double Now=H.GetWorld()->GetTimeSeconds();
    auto* Move=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    if(!Move || bAir || Now<Next || LastLinked<0. || Now<LastLinked || Now-LastLinked>.14 ||
       Accel.ContainsNaN() || Accel.SizeSquared2D()<64. || Move->Velocity.Size2D()<85. ||
       Move->Velocity.Size2D()>790. || FVector::DotProduct(Accel.GetSafeNormal2D(),Move->Velocity.GetSafeNormal2D())<.47)
    {
        Pushed=-1.;
        return false;
    }
    if(Pushed<0.) Pushed=Now;
    if(Now-Pushed<ArmTime || Squash<.75) return false;
    // Aim for 77 cm while walking and 1.06 m on a run. Authoritative
    // gravity and the existing horizontal velocity define the parabola.
    const double Gravity=-double(Move->GetGravityZ());
    if(!FMath::IsFinite(Gravity) || Gravity<=0.) return false;
    const double Impulse=FMath::Sqrt(2.*Gravity*(H.bRunning?106.:77.));
    Pushed=-1.;
    if(!Track::Clear(H,*Move,Impulse)){Next=Now+.26;return false;}
    SpeedZ=Impulse;
    bAir=true;
    bRisen=bDown=false;
    Launched=Now;
    Height=0.;
    Start=Last=H.GetActorLocation();
    return true;
}
}

