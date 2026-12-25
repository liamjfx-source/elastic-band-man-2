#include "EBMReachHand.h"
#include "../EBMWorld.h"
#include "../Journey/EBMJourney.h"
#include "../FieldBook/EBMLooseBand.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../EBMProgression.h"
#if __has_include("../Calderwick/EBMCalderwick.h")
#include "../Calderwick/EBMCalderwick.h"
#endif
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMReach
{
namespace
{
double Smooth(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
FVector Chest(const AEBMCharacter& H){return H.GetActorLocation()+FVector(0,0,34);}
double Range(const AEBMCharacter& H)
{
    const int32 Level=EBMProgression::ClampLevel(H.Level(EEBMSkill::Elasticity));
    return 585.+355.*(Level-1.)/999.;
}
bool Standing(AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    auto* C=Cast<APlayerController>(H.GetController());
    auto* M=H.GetCharacterMovement();
    return W && !W->IsPaused() && W->GetNetMode()==NM_Standalone && H.HasAuthority() &&
        C && C->IsLocalController() && C->GetPawn()==&H && !C->IsMoveInputIgnored() &&
        !C->IsLookInputIgnored() && M && M->IsMovingOnGround() && !H.GetAttachParentActor() &&
        H.GetActorEnableCollision() && !H.IsHidden() && H.Bands>0 && !H.bGrappling &&
        !H.bCharging && H.GetVelocity().SizeSquared()<105.*105. &&
        !H.GetActorLocation().ContainsNaN() && H.GetMesh() && H.GetMesh()->IsVisible();
}
bool Sight(UWorld& W,const AEBMCharacter& H,const FVector& Eye,const FVector& Point)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReachAim),true,&H);
    return !W.LineTraceTestByChannel(Eye,Point,ECC_Visibility,Q);
}
}

bool FHand::Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMReachHand"));
    return On;
}

bool FHand::Path(AEBMCharacter& H,const FVector& Goal,bool Right,bool Ring) const
{
    const FVector Root=Chest(H);
    const FVector A=Root+H.GetActorRightVector()*(Right?17.:-17.);
    const double Reach=Range(H);
    if(Goal.ContainsNaN() || FVector::DistSquared(Root,Goal)>Reach*Reach) return false;
    // Check both the actor's line and the volume of the travelling object.
    // Never ignore the fixture's whole actor. One host can own a whole city.
    UWorld& World=*H.GetWorld();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMReachLine),false,&H);
    const auto Shape=FCollisionShape::MakeSphere(Ring?22.f:8.f);
    return Sight(World,H,Root,Goal) &&
        !World.SweepTestByChannel(A,Goal,FQuat::Identity,ECC_Visibility,Shape,Q) &&
        !World.SweepTestByChannel(A,Goal,FQuat::Identity,ECC_Pawn,Shape,Q);
}

bool FHand::Select(AEBMCharacter& H,const FVector& Eye,const FVector& Ray,bool Free)
{
    if(!Enabled() || !Free || !Standing(H) || Eye.ContainsNaN() || Ray.ContainsNaN() ||
       !Ray.IsNormalized()) return false;
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Run->Writable()) return false;
    if(Active()) return true;
    double Best=TNumericLimits<double>::Max();
    AActor* Pick=nullptr;
    int32 Which=INDEX_NONE;
    FVector Point=FVector::ZeroVector;
    bool Right=true;
    const auto Candidate=[&](AActor* Actor,int32 Id,const FVector& P,double Size)
    {
        const FVector Delta=P-Eye;
        const double Depth=FVector::DotProduct(Delta,Ray);
        const FVector Arm=P-Chest(H);
        if(!IsValid(Actor) || Actor->IsHidden() || P.ContainsNaN() || Depth<=0. ||
           Arm.SizeSquared()<155.*155. || Arm.SizeSquared()>FMath::Square(Range(H))) return;
        if(FVector::DotProduct(H.GetActorForwardVector(),Arm.GetSafeNormal2D())<-.3) return;
        const double Radius=Size+FMath::Min(16.,Depth*.009);
        const double Error=(Delta-Ray*Depth).SizeSquared()/(Radius*Radius);
        if(Error>1. || !Sight(*H.GetWorld(),H,Eye,P)) return;
        const double Score=Error+.000025*Depth;
        if(Score>=Best) return;
        const bool Side=FVector::DotProduct(Arm,H.GetActorRightVector())>=0.;
        if(!Path(H,P,Side,Id==INDEX_NONE)) return;
        Best=Score;
        Pick=Actor;
        Which=Id;
        Point=P;
        Right=Side;
    };
    if(H.Bands<H.MaxBands())
    {
        for(TActorIterator<AEBMLooseBand> It(H.GetWorld());It;++It)
        {
            FVector Rest;
            if(It->CanPull(H,Run->Ticket().Session,Rest)) Candidate(*It,INDEX_NONE,Rest,23.);
        }
    }
#if defined(EBM_WHEEL_REACH_V1)
    for(TActorIterator<AEBMCalderwick> It(H.GetWorld());It;++It)
    {
        TArray<FWheel> Choices;
        It->ReachableWheels(H,Choices);
        for(const auto& V:Choices)
        {
            if(FVector::DotProduct(Chest(H)-V.Hub,V.Normal)>35.)
                Candidate(*It,V.Index,V.Hub,36.);
        }
    }
#endif
    if(!Pick) return false;
    Fixture=Pick;
    Session=Run->Ticket().Session;
    Origin=H.GetActorLocation();
    End=Point;
    Wrist=Chest(H);
    Start=H.GetWorld()->GetTimeSeconds();
    Valve=Which;
    bRight=Right;
    return true;
}

bool FHand::Still(AEBMCharacter& H) const
{
    if(!Active() || !Standing(H) || !Fixture.IsValid() || Fixture->IsHidden() ||
       Fixture->GetWorld()!=H.GetWorld() || !H.GetActorLocation().Equals(Origin,22.)) return false;
    auto* Run=UEBMJourney::Find(H);
    if(!Run || !Run->Writable() || Run->Ticket().Session!=Session) return false;
    if(Valve==INDEX_NONE)
    {
        FVector Anchor;
        auto* Band=Cast<AEBMLooseBand>(Fixture.Get());
        if(!Band || !Band->CanPull(H,Session,Anchor) || !End.Equals(Anchor,.5)) return false;
    }
    return Path(H,End,bRight,Valve==INDEX_NONE);
}

void FHand::Tick(AEBMCharacter& H,bool Free)
{
    if(!Active()) return;
    if(!Free || !Still(H)){Cancel();return;}
    const double T=H.GetWorld()->GetTimeSeconds()-Start;
    if(!FMath::IsFinite(T) || T<0. || T>=.76){Cancel();return;}
    Phase=T;
    const FVector Base=Chest(H)+H.GetActorRightVector()*(bRight?17.:-17.);
    const FVector Aim=(End-Base).GetSafeNormal();
    const double CastOut=Smooth((T-.035)/.225);
    const double Back=Smooth((T-.389)/.315);
    Wrist=FMath::Lerp(Base+Aim*38.,End,CastOut*(1.-Back));
    if(Valve!=INDEX_NONE && T>=.26 && !bTurned)
    {
#if defined(EBM_WHEEL_REACH_V1)
        auto* District=Cast<AEBMCalderwick>(Fixture.Get());
        if(!District || T>.45 || !District->TurnRemoteWheel(H,Valve,End)){Cancel();return;}
        bTurned=true;
#else
        Cancel();
#endif
    }
}

bool FHand::Carry(AEBMCharacter& H,AEBMLooseBand& Item,FVector& Here) const
{
    // The original band remains the only collector. Its ordinary line,
    // distance, session, health cap, receipt and one-shot checks still run.
    if(Valve!=INDEX_NONE || Fixture.Get()!=&Item || Phase<.26 || !Still(H) ||
       !AEBMController::CanReach(H)) return false;
    Here=Wrist;
    return true;
}

bool FHand::Sample(AEBMCharacter& H,USkeletalMeshComponent& Mesh,EBMCoilReach::FFrame& Out) const
{
    if(!Active() || !Fixture.IsValid() || H.GetMesh()!=&Mesh || !Standing(H)) return false;
    const FTransform X=Mesh.GetComponentTransform();
    if(X.ContainsNaN() || X.GetScale3D().GetMin()<=0.) return false;
    const FVector Up=FVector::UpVector;
    const FVector Forward=(End-Chest(H)).GetSafeNormal2D();
    const FVector Right=FVector::CrossProduct(Up,Forward);
    if(Forward.IsNearlyZero()) return false;
    const double Form=Smooth(Phase/.105)*(1.-Smooth((Phase-.6)/.16));
    const double Pull=Smooth(Phase/.24)*(1.-Smooth((Phase-.38)/.28));
    const int32 Hand=bRight?1:0;
    EBMCoilReach::FFrame Pose;
    Pose.Active=true;
    Pose.Up=X.InverseTransformVectorNoScale(Up);
    Pose.Ahead=X.InverseTransformVectorNoScale(Forward);
    Pose.Side=X.InverseTransformVectorNoScale(Right);
    Pose.Aim=X.InverseTransformVectorNoScale((End-Chest(H)).GetSafeNormal());
    Pose.Lean=.25*Pull;
    Pose.Length=1.+.16*Pull;
    Pose.Turn=Form*FMath::Clamp(FMath::DegreesToRadians(FMath::UnwindDegrees(
        Forward.Rotation().Yaw-H.GetActorRotation().Yaw)),-1.05,1.05);
    Pose.Wrist[Hand]=X.InverseTransformPosition(Wrist);
    Pose.Grip[Hand]=Form;
    Pose.ReachHand=Hand;
    Out=Pose;
    return true;
}
}

