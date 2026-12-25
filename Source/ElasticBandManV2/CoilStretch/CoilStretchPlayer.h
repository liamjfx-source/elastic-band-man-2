// Include in the private #103 + Classic Coil translation unit only.
// PreUpdate runs on the game thread, Evaluate uses only the captured pose.
#pragma once
#include "CoilStretchPose.h"
#include "../EBMWorld.h"
#include "../StretchTargeting/EBMPingMovement.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMCoilReach
{
inline bool Enabled()
{
    static const bool OptOut=FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose"));
    return !OptOut && AEBMController::UnifiedStretchEnabled();
}

namespace Control
{
inline double Unit(double X){return FMath::Clamp(X,0.,1.);}
inline double Ease(double X){X=Unit(X);return X*X*(3.-2.*X);}
inline double Bell(double X){return FMath::Sin(Unit(X)*UE_DOUBLE_PI);}

inline double ArcAge(const EBMStretchTarget::Arc& Path,const FVector& At,const FVector& Velocity)
{
    // #103 samples a ballistic arc with constant horizontal velocity and
    // no air control. Project the *actual* capsule onto that path. Purely
    // vertical pings use the exact vertical velocity set in PhysFalling.
    const FVector Start=EBMStretchNative::ToVector(Path.start);
    const FVector D=EBMStretchNative::ToVector(Path.end)-Start;
    const FVector P=At-Start;
    const double Horiz=D.SizeSquared2D();
    if(Horiz>1.) return Path.seconds*Unit((P.X*D.X+P.Y*D.Y)/Horiz);
    if(P.SizeSquared()<.01 && Velocity.SizeSquared()<.01) return 0.;
    return FMath::Clamp((Path.velocity.z-Velocity.Z)/FMath::Max(1.,Path.gravity),0.,Path.seconds);
}

inline FVector LimitReach(AEBMCharacter& Hero,const FVector& Start,const FVector& End)
{
    // A visual guard only. This trace cannot accept a marker, grip a prop,
    // change the trajectory, start a grapple or move the pawn.
    const FVector V=End-Start;
    if(V.SizeSquared()<1.) return Start;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMCoilArm),false,&Hero);
    FHitResult Hit;
    if(!Hero.GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Pawn,
                                             FCollisionShape::MakeSphere(10.f),Q)) return End;
    return Start+V.GetSafeNormal()*FMath::Max(0.,double(Hit.Distance)-6.);
}
}

class FPlayer
{
    FRig Rig;
    FFrame Pose;
    TWeakObjectPtr<USkeletalMesh> Bound;
    TWeakObjectPtr<AEBMCharacter> Owner;
    double Yaw=0.,Pitch=0.,Wind=0.,Recovery=0.,TimeInAir=0.,Relax=0.;
    double LastPress=0.,LastFall=0.;
    bool bHeading=false,bLaunched=false,bPostFlight=false;
    FFrame FadeFrom;
    bool bWide=false;
    double HangSeconds=0.;

    void Reset()
    {
        Pose=FFrame{};
        HangSeconds=0.;
        FadeFrom=FFrame{};
        bHeading=bLaunched=bPostFlight=false;
        Yaw=Pitch=Wind=Recovery=TimeInAir=Relax=LastPress=LastFall=0.;
    }

    void Hang(const AEBMCharacter& Hero,const FTransform& Basis,double Dt)
    {
        const FVector Lip=Hero.CoilGripEdge;
        const FVector Out=Hero.CoilGripOut.GetSafeNormal2D();
        if(Lip.ContainsNaN() || Out.ContainsNaN() || Out.IsNearlyZero() ||
           Basis.ContainsNaN() || Basis.GetScale3D().GetMin()<=0. ||
           FVector::Dist(Lip,Hero.GetActorLocation())>250.) {Reset();return;}
        if(!Pose.Hanging) Reset();
        HangSeconds+=Dt;
        const double T=HangSeconds;
        const double Catch=FMath::Exp(-1.9*T);
        const double Bounce=FMath::Sin(6.45*T)+.4*Catch*FMath::Sin(12.9*T);
        const FVector Z=FVector::UpVector;
        const FVector Side=FVector::CrossProduct(Z,-Out);
        Pose.Active=Pose.Hanging=true;
        Pose.Ahead=Basis.InverseTransformVectorNoScale(-Out);
        Pose.Side=Basis.InverseTransformVectorNoScale(Side);
        Pose.Up=Basis.InverseTransformVectorNoScale(Z);
        // The grip stays on the top/front corner. Shoulders are nearly
        // directly below. Ankles lag tension by about one tenth of a second.
        Pose.Shoulders=Basis.InverseTransformPosition(Lip+Out*27.-Z*(112.+17.*Bounce));
        for(int32 S=0;S<2;++S)
            Pose.Wrist[S]=Basis.InverseTransformPosition(Lip+Out*4.+Z*2.+Side*(S?19.:-19.));
        Pose.LegPull=1.45+.23*FMath::Sin(6.45*T-.61)+.08*Catch*FMath::Sin(12.9*T-.61);
    }

    void AimAt(const FVector& Desired,double BaseYaw,double Dt,bool bLaunch)
    {
        const double Horiz=Desired.Size2D();
        const double TgtYaw=Horiz>.001 ? Desired.Rotation().Yaw : (bHeading?Yaw:BaseYaw);
        const double TgtPitch=FMath::Clamp(Desired.Rotation().Pitch,-57.,81.);
        if(!bHeading)
        {
            Yaw=TgtYaw;
            Pitch=TgtPitch;
            bHeading=true;
            return;
        }
        // Shortest path across north. Never interpolate a unit vector
        // through zero on a sudden reversal or over the top of the arc.
        const double Rate=1.-FMath::Exp(-Dt*(bLaunch?25.:17.));
        Yaw=FMath::UnwindDegrees(Yaw+Rate*FMath::UnwindDegrees(TgtYaw-Yaw));
        Pitch=FMath::Lerp(Pitch,TgtPitch,Rate);
    }

    void EaseOut(double Dt)
    {
        using namespace Control;
        if(!Pose.Active) return;
        if(Relax<=0.) {FadeFrom=Pose;Relax=.13;}
        Relax=FMath::Max(0.,Relax-Dt);
        const double W=Ease(Relax/.13);
        Pose=FadeFrom;
        Pose.Grip[0]*=W;
        Pose.Grip[1]*=W;
        Pose.Trail*=W;
        Pose.Length=1.+(Pose.Length-1.)*W;
        Pose.Turn*=W;
        Pose.Lean*=W;
        if(Relax==0.) {Pose=FFrame{};bHeading=false;}
    }

    void Grounded(double Dt)
    {
        using namespace Control;
        if(Recovery<=0.) {EaseOut(Dt);return;}
        Recovery=FMath::Max(0.,Recovery-Dt);
        const double T=.36-Recovery;
        const double Load=Bell(T/.165);
        const double Return=Bell((T-.133)/.227);
        const double Impact=FMath::Clamp(LastFall/980.,.35,1.);
        const double W=1.-Ease(T/.11);
        // Follow the artist's Land bend. Contact is an observed floor,
        // never a prediction from the preview or a timer at the apex.
        Pose=FadeFrom;
        Pose.Length=1.+(FadeFrom.Length-1.)*W+Impact*(-.23*Load+.095*Return);
        Pose.Lean=FadeFrom.Lean*W+Impact*(.19*Load-.047*Return);
        Pose.Turn=FadeFrom.Turn*W;
        Pose.Grip[0]*=W;
        Pose.Grip[1]*=W;
        Pose.Trail=0.;
        Pose.Active=Recovery>0.;
        if(!Pose.Active) {Pose=FFrame{};bHeading=false;}
    }

public:
    // One instance belongs to one Classic Coil FAnimInstanceProxy.
    void Capture(USkeletalMeshComponent* Mesh,bool bOtherPose,float DeltaSeconds)
    {
        using namespace Control;
        using EBMStretchTarget::Result;
        if(!IsInGameThread() || !Enabled() || bOtherPose || !IsValid(Mesh) ||
           !Mesh->IsVisible() || !FMath::IsFinite(DeltaSeconds)) {Reset();return;}
        auto* Hero=Cast<AEBMCharacter>(Mesh->GetOwner());
        if(!IsValid(Hero) || Hero->GetMesh()!=Mesh || Hero->IsHidden() ||
           Hero->GetAttachParentActor() || Hero->Bands<=0 || Hero->bWaitingAfterWorldFall ||
           !Hero->GetWorld() ||
           Hero->GetNetMode()!=NM_Standalone) {Reset();return;}
        const bool bHang=Hero->RoofPhase==AEBMCharacter::ERoofPhase::Hang;
        if(!bHang && (Pose.Hanging || Hero->RoofPhase!=AEBMCharacter::ERoofPhase::None))
            {Reset();return;}
        auto* PC=Cast<AEBMController>(Hero->GetController());
        auto* Move=Cast<UEBMPingMovement>(Hero->GetCharacterMovement());
        if(!PC || !Move || !PC->IsLocalController() || PC->GetPawn()!=Hero ||
           (!bHang && (PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() ||
           Hero->bHeroPalettePicker || PC->bMiniMapExpanded || PC->bKeyMarkerSettingsOpen)))
            {Reset();return;}
        if(Hero->GetWorld()->IsPaused()) return;
        USkeletalMesh* Skin=Mesh->GetSkeletalMeshAsset();
        if(!IsValid(Skin)) {Reset();return;}
        if(Bound.Get()!=Skin || Owner.Get()!=Hero)
        {
            Reset();
            Bound=Skin;
            Owner=Hero;
            const bool bBound=Rig.Bind(Skin);
            UE_LOG(LogTemp,Display,TEXT("EBM_COIL_REACH rig=%s bones=%d"),
                   bBound?TEXT("bound"):TEXT("rejected"),Skin->GetRefSkeleton().GetNum());
        }
        if(!Rig.Valid) return;
        const double Dt=FMath::Clamp(double(DeltaSeconds),0.,.12);
        if(bHang) {Hang(*Hero,Mesh->GetComponentTransform(),Dt);return;}
        const bool bGround=Move->IsMovingOnGround();
        const bool bFlight=Move->InPing() && Move->Destination().Ready();
        const bool bHook=!bFlight && Hero->bGrappling && !Hero->Anchor.ContainsNaN();
        const bool bAiming=!bFlight && !bHook && bGround && PC->StretchOwner.Get()==Hero &&
            PC->PingDriver.State()==EBMStretchTarget::Phase::Charging;
        if(!bFlight && !bHook && !bAiming)
        {
            Wind=0.;
            LastPress=0.;
            if(bLaunched) {bPostFlight=true;bLaunched=false;TimeInAir=0.;}
            if(bPostFlight)
            {
                if(bGround)
                {
                    Recovery=.36;
                    FadeFrom=Pose;
                    Relax=0.;
                    bPostFlight=false;
                    UE_LOG(LogTemp,Verbose,TEXT("EBM_COIL_REACH floor"));
                }
                else
                {
                    TimeInAir+=Dt;
                    LastFall=FMath::Max(LastFall,-Hero->GetVelocity().Z);
                    // Ordinary falling takes over on a lost/blocked path.
                    if(!Move->IsFalling() || TimeInAir>1.5) bPostFlight=false;
                }
            }
            if(bGround && Recovery>0.) Grounded(Dt);
            else {Recovery=0.;EaseOut(Dt);}
            return;
        }

        const FTransform Basis=Mesh->GetComponentTransform();
        const FVector Origin=Hero->GetActorLocation();
        if(Basis.ContainsNaN() || Basis.GetScale3D().GetMin()<=0. || Origin.ContainsNaN())
            {Reset();return;}
        const auto Dir=[&Basis](const FVector& World){return Basis.InverseTransformVectorNoScale(World);};
        const auto Pos=[&Basis](const FVector& World){return Basis.InverseTransformPosition(World);};
        const double BaseYaw=Hero->GetActorRotation().Yaw;
        const FVector Up=FVector::UpVector;
        const FVector Shoulder=Origin+Up*(Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.40);
        const bool bNew=bFlight && !bLaunched;
        FFrame Out;
        Out.Active=true;
        Out.Up=Dir(Up);
        Relax=Recovery=0.;
        bPostFlight=false;
        double Age=0.,SecondsLeft=0.,Phase=0.,Lift=0.,Power=0.,Tier=0.;
        FVector Desired=Hero->GetActorForwardVector();
        if(bFlight)
        {
            const auto& Preview=Move->Destination();
            const auto& Path=Preview.Path;
            const FVector V=Hero->GetVelocity();
            Age=ArcAge(Path,Origin,V);
            SecondsLeft=FMath::Max(0.,Path.seconds-Age);
            Phase=Unit(Age/Path.seconds);
            Desired=EBMStretchNative::ToVector(Path.velocity)-Up*(Path.gravity*Age);
            Power=Unit(Preview.Charge);
            Tier=Unit((Preview.Elasticity-1.)/99.);
            Lift=Ease(Age/.135)*(1.-Ease((.38-SecondsLeft)/.34));
            LastFall=FMath::Max(0.,-Desired.Z);
            if(bNew) UE_LOG(LogTemp,Verbose,
                TEXT("EBM_COIL_REACH swept flight duration=%.3f charge=%.3f"),Path.seconds,Power);
        }
        else if(bAiming)
        {
            const auto& Preview=PC->PingDriver.Preview();
            const bool bShown=Preview.bHasSurface && Preview.Surface.IsValid() &&
                !Preview.LandingSurface.ContainsNaN() && Preview.State!=Result::TooClose;
            if(bShown) Desired=Preview.LandingSurface-Origin;
            if(Preview.Path.Valid())
            {
                const auto Velocity=EBMStretchNative::ToVector(Preview.Path.velocity);
                Desired=Desired.GetSafeNormal()*.74+Velocity.GetSafeNormal()*.26;
            }
            // An invalid surface can wind up. Only an accepted flight ever
            // fires or stretches the legs. The UI remains the source of truth.
            Power=Unit(PC->StretchChargeFraction);
            if(!bShown || Preview.State==Result::Blocked || Preview.State==Result::OutOfRange)
                Power*=.48;
            Tier=Unit((Preview.Elasticity-1.)/99.);
        }
        else
        {
            Desired=Hero->Anchor-Shoulder;
            Power=Unit(Desired.Size()/520.);
        }
        if(Desired.ContainsNaN()) {Reset();return;}
        if(Desired.IsNearlyZero()) Desired=Hero->GetActorForwardVector();
        AimAt(Desired,BaseYaw,Dt,bFlight);
        const FVector Ahead=FRotator(0,Yaw,0).Vector();
        const FVector Side=FVector::CrossProduct(Up,Ahead).GetSafeNormal();
        const FVector Aim=FRotator(Pitch,Yaw,0).Vector();
        const double Twist=FMath::DegreesToRadians(FMath::UnwindDegrees(Yaw-BaseYaw));
        Out.Ahead=Dir(Ahead);
        Out.Side=Dir(Side);
        Out.Aim=Dir(Aim);
        Wind=bFlight?0.:FMath::Min(1.,Wind+Dt/.143);
        const double WindWeight=Ease(Wind);
        const auto Hand=[&](int32 I,const FVector& Target,double Weight)
        {
            const FVector From=Shoulder+Side*(I==0?-12.:12.);
            const FVector Safe=LimitReach(*Hero,From,Target);
            Out.Wrist[I]=Pos(Safe);
            Out.Grip[I]=Unit(Weight)*Ease((FVector::Dist(From,Safe)-13.)/25.);
        };
        if(bAiming)
        {
            // The left hand sights the selected mark, the right winds back.
            const double Draw=Ease(Power);
            const double Tension=WindWeight*(.4+.6*Draw);
            const double Pull=73.+72.*Draw+21.*Tier*Draw;
            Out.Turn=FMath::Clamp(Twist,-1.05,1.05)*WindWeight;
            Out.Lean=-.115*Tension;
            Out.Length=1.-.165*Tension;
            Hand(0,Shoulder-Side*33.+Aim*Pull-Up*(11.*Draw),WindWeight*.97);
            Hand(1,Shoulder+Side*(45.+39.*Draw)-Ahead*(53.+66.*Draw)-Up*22.,Tension);
            LastPress=Power;
        }
        else if(bFlight)
        {
            const double Draw=FMath::Max(LastPress,Power);
            const double Snap=Bell(Age/.315);
            const double Through=Ease(Age/.106);
            const double Free=Ease(SecondsLeft/.31);
            const double Launch=Through*Free;
            const double Open=Ease(Age/.235);
            const double Push=(110.+Draw*37.+Tier*19.+Snap*36.)*Free;
            const double Slide=FMath::Sin(Phase*UE_DOUBLE_PI*2.);
            const double Length=1.+Lift*(.27+.09*Draw+.10*Snap);
            Out.Length=FMath::Lerp(1.-.165*Draw,Length,Through);
            Out.Lean=Lift*(.41-.23*Aim.Z)+.14*Snap*Free;
            Out.Turn=FMath::Clamp(Twist,-1.36,1.36)*Free;
            Out.Trail=Lift*.96;
            Out.Stride=Slide;
            Hand(0,Shoulder-Side*(25.+14.*Slide)+Aim*(Push+13.)+Up*(18.*Lift),Free);
            // Route the drawing arm around the outside before reaching.
            const FVector Back=Shoulder+Side*76.-Ahead*(57.+60.*Draw)-Up*23.;
            const FVector Drive=Shoulder+Side*32.+Aim*(Push*.88)+Up*(16.*Lift);
            const FVector Around=(Up*62.+Side*79.)*Bell(Open);
            Hand(1,FMath::Lerp(Back,Drive,Open)+Around,Free*(.8+.2*Launch));
        }
        else
        {
            Out.Turn=FMath::Clamp(Twist,-.94,.94)*WindWeight;
            Out.Lean=.18*Power*WindWeight;
            Out.Length=1.+.17*Power*WindWeight;
            // #44's right palm grips. Its existing tether owns the actual
            // anchor and gameplay distance once beyond the visual arm limit.
            const FVector Reach=Hero->Anchor-Shoulder;
            Hand(1,Shoulder+Reach.GetClampedToMaxSize(218.),WindWeight);
            LastPress=0.;
        }
        // Cap twist velocity at the signed yaw seam when aiming behind
        // the hero. The target can pass north without snapping the spine.
        const double PreviousTurn=Pose.Active?Pose.Turn:0.;
        Out.Turn=PreviousTurn+FMath::Clamp(Out.Turn-PreviousTurn,-Dt*6.8,Dt*6.8);
        bLaunched=bFlight;
        Pose=Out;
    }

    void PreUpdate(USkeletalMeshComponent* Mesh,bool bOtherPose,float Dt)
    {
        if(!IsInGameThread()) return;
        Capture(Mesh,bOtherPose,Dt);
        // The narrow reference box does not enclose a 2 m moving hand.
        // Only change draw bounds on entry and exit. Never touch collision.
        if(bWide!=Pose.Active && IsValid(Mesh))
        {
            bWide=Pose.Active;
            Mesh->SetBoundsScale(bWide?8.f:1.35f);
        }
    }

    void Apply(FCompactPose& Output) const
    {
        EBMCoilReach::Evaluate(Rig,Pose,Output);
    }
};
}

