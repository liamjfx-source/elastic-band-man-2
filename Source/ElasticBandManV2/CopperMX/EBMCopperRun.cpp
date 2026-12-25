#include "EBMCopperMeet.h"

namespace EBMCopper
{
bool FMeet::Same(AEBMCharacter& H) const
{
    const auto* G=UEBMJourney::Find(H);
    return Selected() && H.GetNetMode()==NM_Standalone && H.HasAuthority() && G && G->Writable() &&
        H.GetMesh() && Mesh.Get()==H.GetMesh() && Skin.IsValid() && Hero.Get()==&H &&
        G->Ticket().Session==Session && Mesh->GetSkeletalMeshAsset()==Skin.Get();
}
bool FMeet::Select(AEBMCharacter& H)
{
    auto* Game=UEBMJourney::Find(H);
    auto* Body=H.GetMesh();
    auto* Asset=Body?Body->GetSkeletalMeshAsset():nullptr;
    if(Selected() || !Game || !Asset || !UEBMCoilAnim::Find(H) || !EBMBook::Ready(H) ||
       !Cast<UEBMPingMovement>(H.GetCharacterMovement()) || !H.GetCapsuleComponent() ||
       UEBMRideClub::Other(H) || UEBMRideClub::Chosen(H)!=INDEX_NONE || !Track.AtStart(H))return false;
    EBMCoilReach::FRig Rig;
    if(!Rig.Bind(Asset) || !Rig.Hands || !Body->GetComponentScale().Equals(FVector::OneVector,.02))return false;
    const auto& Ref=Asset->GetRefSkeleton();
    for(int32 I=0;I<2;++I)
    {
        const int32 Finger=Ref.FindBoneIndex(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        const int32 Foot=Ref.FindBoneIndex(I?TEXT("foot_r"):TEXT("foot_l"));
        if(Finger<0 || Foot<0)return false;
        FTransform Local=Ref.GetRefBonePose()[Foot];
        for(int32 P=Ref.GetParentIndex(Foot);P>=0;P=Ref.GetParentIndex(P))Local*=Ref.GetRefBonePose()[P];
        Soles[I]=(Body->GetRelativeTransform().GetRotation()*Local.GetRotation()).GetNormalized();
        Knuckle[I]=Ref.GetRefBonePose()[Finger].GetTranslation().Size()*.72;
        if(!Soles[I].IsNormalized() || !FMath::IsFinite(Knuckle[I]) || Knuckle[I]<.08 || Knuckle[I]>24.)return false;
    }
    FPoint P;
    if(!Track.Project(H.GetActorLocation(),P))return false;
    S=P.S;
    Progress=Track.Difference(S,0.);
    Session=Game->Ticket().Session;
    Hero=&H;
    Mesh=Body;
    Skin=Asset;
    Last=Previous=H.GetActorLocation();
    return Session.IsValid();
}
void FMeet::End()
{
    FStrip Layout=MoveTemp(Track);
    *this=FMeet{};
    Track=MoveTemp(Layout);
}
bool FMeet::Free(AEBMCharacter& H) const
{
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    if(!Same(H) || UEBMRideClub::Other(H) || UEBMRideClub::Chosen(H)!=INDEX_NONE ||
       !M || M->InPing() || H.bGrappling || H.bCharging || H.Swing.Active() || H.ReachHand.Active() ||
       H.GetAttachParentActor() || H.IsPlayingRootMotion() || H.bIsCrouched || M->bWantsToCrouch ||
       H.IsHidden() || !H.GetActorEnableCollision() || !H.GetCapsuleComponent() || !Mesh->IsVisible() ||
       H.Target || H.Bands<=0 || !H.Aggro.IsEmpty() || H.PendingSpecial.IsValid() ||
       !AEBMController::CanFreeSwing(H) || !H.GetController() ||
       H.GetController()->IsMoveInputIgnored() || H.GetController()->IsLookInputIgnored())return false;
    if(M->IsFalling())return Airborne>=0. && H.GetWorld()->GetTimeSeconds()-Airborne<1.62;
    auto* Base=M->CurrentFloor.HitResult.GetComponent();
    return M->MovementMode==MOVE_Walking && M->CurrentFloor.IsWalkableFloor() && IsValid(Base) &&
        Base->GetMobility()==EComponentMobility::Static && !Base->IsSimulatingPhysics();
}
bool FMeet::Rolling(AEBMCharacter& H) const
{
    if(Linked<0. || !Free(H) || Airborne>=0.)return false;
    const double Gap=H.GetWorld()->GetTimeSeconds()-Linked;
    return Gap>=0. && Gap<=.15;
}

// Preview only a short natural arc from the *real* rising face. No target snap.
// The ordinary falling owner handles all subsequent changes in air steering.
bool FMeet::Launch(AEBMCharacter& H,const FVector& Push,double& SpeedZ)
{
    auto* M=H.GetCharacterMovement();
    const double Now=H.GetWorld()->GetTimeSeconds();
    const double Speed=H.GetVelocity().Size2D();
    FPoint P;
    if(!Rolling(H) || Start<0. || Now<Cooldown || !M || Push.ContainsNaN() ||
       Speed<740. || Speed>Pace+50. || !Track.Project(H.GetActorLocation(),P) ||
       !Track.AtRamp(P.S) || FMath::Abs(P.Side)>Track.Width*.76)return false;
    const FVector Flat=H.GetVelocity().GetSafeNormal2D()*Speed;
    if(FVector::DotProduct(P.F,Flat.GetSafeNormal())<.86 ||
       FVector::DotProduct(Push.GetSafeNormal2D(),P.F)<.57)return false;
    const double Gravity=-M->GetGravityZ();
    const FVector Normal=M->CurrentFloor.HitResult.ImpactNormal;
    const double Grade=-FVector::DotProduct(Normal,Flat.GetSafeNormal())/FMath::Max(.1,Normal.Z);
    if(!FMath::IsFinite(Gravity) || Gravity<600. || Gravity>1800. ||
       !FMath::IsFinite(Grade) || Grade<.105 || Grade>.64)return false;
    const double Up=FMath::Clamp(Speed*Grade*1.31+87.,201.,492.);
    const auto* Cap=H.GetCapsuleComponent();
    const double Half=Cap->GetScaledCapsuleHalfHeight();
    const double Radius=Cap->GetScaledCapsuleRadius();
    auto* World=H.GetWorld();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMCopperArc),false,&H);
    const auto Shape=FCollisionShape::MakeCapsule(float(Radius),float(Half));
    const FVector Origin=H.GetActorLocation(),Z=FVector::UpVector;
    FVector A=Origin+Z*1.5;
    for(int32 I=1;I<=32;++I)
    {
        const double Time=I*.04;
        const FVector B=Origin+Flat*Time+Z*((Up-.5*Gravity*Time)*Time+1.5);
        FPoint TrackPoint;
        if(!Track.Project(B,TrackPoint) || FMath::Abs(TrackPoint.Side)>Track.Width-Radius-12.)return false;
        FHitResult Hit;
        if(World->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Pawn,Shape,Q))
        {
            auto* Floor=Hit.GetComponent();
            if(Time<.27 || Time*Gravity<=Up || !Hit.IsValidBlockingHit() || !M->IsWalkable(Hit) ||
               !IsValid(Floor) || Floor->GetMobility()!=EComponentMobility::Static ||
               FMath::Abs(Hit.Location.Z-Half-TrackPoint.P.Z)>75.)return false;
            for(double K:{-1.,1.})
            {
                FHitResult Edge;
                if(!Surface(*World,Hit.Location+TrackPoint.F*(K*.5*WheelBase),8.,Half+72.,&H,Edge) ||
                   FMath::Abs(Edge.ImpactPoint.Z-Hit.ImpactPoint.Z)>44.)return false;
            }
            SpeedZ=Up;
            Airborne=Now;
            FlightFrom=Origin;
            Peak=0.;
            Descended=false;
            return true;
        }
        A=B;
    }
    return false;
}

bool FMeet::Cross(AEBMCharacter& H,double Dt)
{
    const double Now=H.GetWorld()->GetTimeSeconds();
    const FVector Here=H.GetActorLocation(),Step=Here-Last;
    const double Span=Step.Size2D();
    FPoint P;
    if(Dt<=0. || Dt>.16 || !FMath::IsFinite(Dt) || !FMath::IsFinite(Span) ||
       (LastStep>=0. && (Now<LastStep || Now-LastStep>.19)) ||
       Span>Dt*(Pace+150.)+7. || FMath::Abs(Step.Z)>Dt*1100.+9. || !Track.Project(Here,P))return false;
    const double Advance=Track.Difference(P.S,S);
    const double Facing=FVector::DotProduct(P.F,Step);
    const bool Air=H.GetCharacterMovement()->IsFalling();
    if(FMath::Abs(Advance)>1.86*Span+7. || FMath::Abs(Advance-Facing)>Span*.91+12. ||
       FMath::Abs(Here.Z-H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-P.P.Z)>(Air?365.:94.))return false;

    bool JustLanded=false;
    if(Airborne>=0.)
    {
        const double Hang=Now-Airborne;
        if(Hang<0. || Hang>1.64)return false;
        Peak=FMath::Max(Peak,Here.Z-FlightFrom.Z);
        if(Air)
        {
            if(H.GetVelocity().Z< -40.)Descended=true;
        }
        else
        {
            if(Descended && Peak>18. && Hang>.21 && FVector::Dist2D(FlightFrom,Here)>150.)++Hops;
            Cooldown=Now+.66;
            Airborne=-1.;
            Landing=Now;
            JustLanded=true;
        }
    }
    const bool Powered=Motor==GFrameCounter || Air || JustLanded;
    if(Span>Dt*82.+2.5 && !Powered)return false;

    const double Before=Progress;
    Progress+=Advance;
    LastStep=Now;
    Last=Here;
    S=P.S;
    if(Progress< -740.)return false;
    if(Start>=0.)Odometer+=Span;
    // Unwrap the lap at gate zero, requiring subsequent markers in order.
    const double Line=Next*Track.Length/Gates;
    if(Before<Line && Progress>=Line)
    {
        if(!Powered || Facing<=0. || FMath::Abs(P.Side)>Track.Width-18.)return false;
        const double Fraction=FMath::Clamp((Line-Before)/FMath::Max(Advance,.001),0.,1.);
        const double Passed=Now-(1.-Fraction)*Dt;
        if(!Next)
        {
            Start=Passed;
            Odometer=Span*(1.-Fraction);
            H.Notify(TEXT("Race on! Follow the lit arrows."));
        }
        else if(Next==Gates)
        {
            if(Start<0. || Air || Odometer<Track.Length*.74 || Passed-Start<Track.Length/(Pace*1.35))return false;
            Finish(H,Passed-Start);
            End();
            return true;
        }
        else if(Next==Gates/2)H.Notify(TEXT("Half a lap. Keep following the arrows!"));
        ++Next;
    }
    return true;
}
}
