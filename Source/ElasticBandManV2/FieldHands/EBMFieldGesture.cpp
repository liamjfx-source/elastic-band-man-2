#if __has_include("../Journey/EBMJourney.h") && __has_include("../Workshop/EBMWorkshop.h")
#include "EBMFieldGesture.h"
#include "../Journey/EBMJourney.h"
#include "../Workshop/EBMWorkshop.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMFieldHands
{
namespace Track
{
static double Ramp(double T,double A,double B)
{
    const double U=FMath::Clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}

static FVector Limit(AEBMCharacter& H,const FVector& From,const FVector& To)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMWorkReach),false,&H);
    FHitResult Hit;
    if(!H.GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeSphere(8.f),Query)) return To;
    return From+(To-From).GetSafeNormal()*FMath::Max(0.,double(Hit.Distance)-4.);
}

static bool OwnsFace(const AActor* A,const AEBMNode* N)
{
    return IsValid(A) && N && (A==N || A->GetOwner()==N || A->GetAttachParentActor()==N);
}
}

bool FGesture::Prepare(AEBMCharacter& H,const AEBMNode* Node,bool Bench)
{
    if(!H.GetWorld() || !H.GetCapsuleComponent() || !H.GetMesh() || !H.GetMesh()->IsVisible() ||
       H.GetMesh()->GetNumBones()!=47 || H.GetAttachParentActor() || H.Bands<=0) return false;
    const auto* Run=UEBMJourney::Find(H);
    if(EBMJourney::Enabled() && (!Run || !Run->Writable())) return false;
    if(Run){bSession=true;Session=Run->Ticket().Session;}
    Body=H.GetMesh();
    Origin=H.GetActorLocation();
    Start=H.GetWorld()->GetTimeSeconds();
    if(Origin.ContainsNaN() || !FMath::IsFinite(Start)) return false;
    const FVector Forward=H.GetActorForwardVector().GetSafeNormal2D();
    const double Floor=Origin.Z-H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(Bench)
    {
        // A recipe may be made at a verified home table as well. Its
        // accepted receipt is sufficient. Don't guess a second station.
        Task=ETask::Assemble;
        if(IsValid(H.Target.Get()) && H.Target->Kind==EEBMKind::Workbench) Source=H.Target.Get();
        Spot=Origin+Forward*71.;
        Spot.Z=Floor+89.;
    }
    else
    {
        if(!IsValid(Node) || Node!=H.Target.Get() || Node->bDepleted || Node->GetWorld()!=H.GetWorld())
            return false;
        Source=H.Target.Get();
        const auto Site=Node->GetActorLocation();
        if(Site.ContainsNaN() || FVector::Dist2D(Site,Origin)>285.) return false;
        Spot=Site;
        const auto Has=[&](const TCHAR* Item){return H.Inventory.FindRef(Item)>0;};
        switch(Node->Kind)
        {
            case EEBMKind::Tree:
                Task=H.bStarterAxe && Has(TEXT("Basic axe"))?ETask::Chop:ETask::Pull;
                Spot.Z=Floor+118.; break;
            case EEBMKind::Rock:
                Task=Run && Has(EBMWorkshop::Sieve)?ETask::Sift:ETask::Scoop;
                Spot.Z=Floor+43.; break;
            case EEBMKind::Scrap:
                Task=Run && Has(EBMWorkshop::Magnet)?ETask::Retrieve:ETask::Sort;
                Spot.Z=Floor+58.; break;
            case EEBMKind::Sawmill: Task=ETask::Mill;Spot.Z=Floor+99.;break;
            case EEBMKind::Workbench: Task=ETask::Assemble;Spot.Z=Floor+93.;break;
            default:return false;
        }
        if(Task!=ETask::Mill && Task!=ETask::Assemble)
        {
            // The actual tick wrote NextAction before calling Act, with
            // axe, rank and workshop effects. Never set a gameplay timer.
            const double Slot=double(H.NextAction)-Start;
            if(FMath::IsFinite(Slot) && Slot>0.) Duration=FMath::Clamp(Slot*.95,.18,.84);
        }
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMWorkFace),true,&H);
        FHitResult Hit;
        if(H.GetWorld()->LineTraceSingleByChannel(Hit,Origin+FVector(0,0,29),Spot,ECC_Visibility,Q))
        {
            if(Track::OwnsFace(Hit.GetActor(),Node)) Spot=Hit.ImpactPoint;
            else if(FVector::Dist2D(Hit.ImpactPoint,Site)>86.) return false;
            else Spot=Hit.ImpactPoint;
        }
    }
    Wrist[0]=TEXT("hand_l");Wrist[1]=TEXT("hand_r");
    Fingers[0]=TEXT("middle_01_l");Fingers[1]=TEXT("middle_01_r");
    const auto* Skin=Body->GetSkeletalMeshAsset();
    if(!Skin) return false;
    const auto& Rig=Skin->GetRefSkeleton();
    for(int32 I=0;I<2;++I)
    {
        const int32 A=Rig.FindBoneIndex(Wrist[I]),B=Rig.FindBoneIndex(Fingers[I]);
        if(A<0 || B<0 || Rig.GetParentIndex(B)!=A) return false;
        Distance[I]=Rig.GetRefBonePose()[B].GetTranslation().Size()*.72*Body->GetComponentScale().GetMax();
        if(!FMath::IsFinite(Distance[I]) || Distance[I]<.05 || Distance[I]>21.) return false;
    }
    return !Spot.ContainsNaN();
}

bool FGesture::Current(AEBMCharacter& H) const
{
    auto* W=H.GetWorld();
    auto* M=H.GetCharacterMovement();
    if(!W || !M || !Body.IsValid() || Body.Get()!=H.GetMesh() || !Body->IsVisible() ||
       H.IsHidden() || !H.IsActorTickEnabled() || !H.GetActorEnableCollision() ||
       !H.IsLocallyControlled() || H.GetNetMode()!=NM_Standalone || !M->IsMovingOnGround() ||
       H.bIsCrouched || M->bWantsToCrouch || !H.GetCapsuleComponent() || H.Bands<=0 ||
       H.bGrappling || H.bCharging || H.PendingSpecial.IsValid() || H.IsPlayingRootMotion() ||
       !AEBMController::CanFreeSwing(H) || H.GetVelocity().SizeSquared2D()>135.*135. ||
       !H.GetActorLocation().Equals(Origin,36.)) return false;
    const auto* Run=UEBMJourney::Find(H);
    if(bSession?(!Run || Run->Ticket().Session!=Session || !Run->Writable()):Run!=nullptr) return false;
    if(IsValid(H.Target.Get()) && H.Target.Get()!=Source.Get()) return false;
    if(Task==ETask::Chop && (!H.bStarterAxe || H.Inventory.FindRef(TEXT("Basic axe"))<=0)) return false;
    if(Task==ETask::Sift && !H.Inventory.FindRef(EBMWorkshop::Sieve)) return false;
    if(Task==ETask::Retrieve && !H.Inventory.FindRef(EBMWorkshop::Magnet)) return false;
    const double Age=W->GetTimeSeconds()-Start;
    return FMath::IsFinite(Age) && Age>=0. && Age<Duration;
}

// Only this game-thread sample reads the actor. The worker receives
// ordinary component-space vectors and normalized rotations by value.
bool FGesture::Sample(AEBMCharacter& H,EBMCoilReach::FFrame& Out)
{
    if(!Current(H)) return false;
    const auto X=Body->GetComponentTransform();
    if(X.ContainsNaN() || X.GetScale3D().GetMin()<.001) return false;
    const double T=(H.GetWorld()->GetTimeSeconds()-Start)/Duration;
    const FVector Z=FVector::UpVector;
    const FVector O=H.GetActorLocation();
    const FVector Chest=O+Z*(H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.38);
    const auto Facing=H.GetActorForwardVector().GetSafeNormal2D();
    FVector A=(Spot-Chest).GetSafeNormal2D();
    if(A.IsNearlyZero()) A=Facing;
    // The game does not forcibly rotate the pawn or its camera on a
    // short click. For a target behind us, work close to the body.
    const bool Close=FVector::DotProduct(A,Facing)<-.20;
    if(Close) A=Facing;
    const FVector Y=FVector::CrossProduct(Z,A);
    const double Yaw=FMath::DegreesToRadians(FMath::UnwindDegrees(A.Rotation().Yaw-Facing.Rotation().Yaw));
    const double Range=Close?80.:FMath::Clamp(FVector::Dist2D(Spot,O),57.,255.);
    const FVector Face=Chest+A*Range+Z*FMath::Clamp(Spot.Z-Chest.Z,-85.,18.);
    using Track::Ramp;
    const double In=Ramp(T,0.,.148),End=1.-Ramp(T,.78,1.);
    Blend=In*End;
    const double Reach=Ramp(T,.085,.413);
    const double Back=Ramp(T,.475,.811);
    const double Push=Reach-Back;
    const double Lift=Ramp(T,.31,.59);
    const double Stretch=.16*Push*FMath::Clamp(Range/150.,.35,1.);
    auto At=[&](double F,double R,double U){return Chest+A*F+Y*R+Z*U;};
    FVector Hand[2]={At(32,-32,-18),At(32,32,-18)};
    FVector Direction[2]={A,A};
    FVector Cross[2]={-Z,Z};
    double Lean=.16*Push,Turn=0.,Length=1.+Stretch;
    Along=A;Up=Z;

    switch(Task)
    {
        case ETask::Chop:
        {
            // Both hands share a haft. A high backswing leads the near
            // elbow, the broad edge lands first and springs back twice.
            const double Fall=Ramp(T,.182,.414);
            const double Echo=Ramp(T,.414,.535)-Ramp(T,.535,.672);
            const double Recover=Ramp(T,.602,.84);
            const double Angle=-.52+1.16*Fall-.24*Echo-.59*Recover;
            Up=Z*FMath::Cos(Angle)+A*FMath::Sin(Angle);
            Along=FVector::CrossProduct(Y,Up).GetSafeNormal();
            const auto Target=Face-Up*47.-Along*14.;
            const auto Grip=FMath::Lerp(At(40,24,3),Target,Fall);
            Hand[0]=FMath::Lerp(Grip,At(41,5,-23),Recover)+Z*(11.*Echo);
            Hand[1]=Hand[0]+Up*21.;
            Direction[0]=(Along+Y*.39).GetSafeNormal();
            Direction[1]=(Along-Y*.39).GetSafeNormal();
            Cross[0]=-Up;Cross[1]=Up;
            Turn=.46-.77*Fall+.24*Echo+.24*Recover;
            Lean=-.14+.49*Fall-.16*Echo-.29*Recover;
            Length=1.-.08*(1.-Fall)+Stretch+.042*Echo;
            break;
        }
        case ETask::Sift:
        {
            // Dip both handles to the stone, lift, then flick side to side.
            const double Scoop=Ramp(T,.05,.30);
            const double Shake=FMath::Sin((T-.48)*UE_DOUBLE_PI*12.)*Ramp(T,.42,.535)*(1.-Ramp(T,.76,.88));
            FVector Mid=FMath::Lerp(At(41,0,-18),Face-A*22.+Z*12.,Scoop);
            Mid=FMath::Lerp(Mid,At(55,Shake*7.,-12.+FMath::Abs(Shake)*3.),Lift);
            const FVector Rail=(Y+Z*(.23*Shake)).GetSafeNormal();
            Up=FVector::CrossProduct(A,Rail).GetSafeNormal();
            for(int32 I=0;I<2;++I)
            {
                Hand[I]=Mid+Rail*(I?23.:-23.);
                Direction[I]=(A+Y*(I?-.36:.36)).GetSafeNormal();
                Cross[I]=I?Up:-Up;
            }
            Lean=.42*(Scoop-Lift)+.11*Lift;
            Turn=.095*Shake;
            break;
        }
        case ETask::Retrieve:
        {
            const double Pull=Ramp(T,.40,.675);
            const auto Tip=(Face-At(42,18,-9)).GetSafeNormal();
            Along=FMath::Lerp(Tip,A,Pull).GetSafeNormal();
            if(Along.IsNearlyZero() || FMath::Abs(Along.Z)>.92) Along=(A-Z*.64).GetSafeNormal();
            Up=FVector::CrossProduct(Along,Y).GetSafeNormal();
            Hand[1]=FMath::Lerp(At(39,25,-9),Face-Along*26.+Z*5.,Reach);
            Hand[1]=FMath::Lerp(Hand[1],At(46,18,-1),Pull);
            Hand[0]=At(33+20.*Pull,-29.+13.*Pull,-25.+18.*Pull);
            Direction[1]=Along;Cross[1]=Up;
            Turn=.15-.37*Push;
            Lean=.32*Push-.08*Pull;
            break;
        }
        case ETask::Mill:
        {
            const double Rest=Ramp(T,.58,.84);
            const FVector Mid=At(54.+23.*Push,0,-27.+23.*Lift-12.*Rest);
            Hand[0]=Mid-Y*19.;Hand[1]=Mid+Y*19.;
            Direction[0]=Direction[1]=(A+Z*.26).GetSafeNormal();
            Cross[0]=-Y;Cross[1]=Y;
            Lean=.19*Push;
            break;
        }
        case ETask::Assemble:
        {
            const double Tap=Ramp(T,.09,.258)-Ramp(T,.272,.44)+Ramp(T,.467,.635)-Ramp(T,.651,.815);
            const double Angle=-.35+1.54*Tap;
            Up=Z*FMath::Cos(Angle)+A*FMath::Sin(Angle);
            Along=FVector::CrossProduct(Y,Up).GetSafeNormal();
            const double Desk=FMath::Clamp(Range-29.,42.,86.);
            Hand[1]=At(Desk,17.,-8.-26.*Tap);
            Hand[0]=At(Desk+2.,-27.,-26.);
            Direction[1]=Along;Cross[1]=Up;
            Turn=.17-.29*Tap;
            Lean=.10+.125*Tap;
            Length=1.-.073*Tap;
            break;
        }
        case ETask::Pull:
        {
            Hand[0]=FMath::Lerp(At(38,-28,-4),Face-Y*12.-A*6.,Push);
            Hand[1]=FMath::Lerp(At(26,28,-11),Face+Y*12.+Z*19.-A*6.,Push);
            Turn=.24*Push-.21*Back;
            Lean=.26*Push-.13*Back;
            break;
        }
        case ETask::Scoop:
        {
            const double Bow=Ramp(T,.05,.335)-Ramp(T,.38,.723);
            const auto Mid=FMath::Lerp(At(41,0,-15),Face+Z*6.-A*11.,Bow);
            Hand[0]=Mid-Y*11.;Hand[1]=Mid+Y*11.;
            Direction[0]=Direction[1]=(A+Z*.18).GetSafeNormal();
            Cross[0]=-Y;Cross[1]=Y;
            Lean=.47*Bow;
            break;
        }
        case ETask::Sort:
        {
            Hand[1]=FMath::Lerp(At(37,21,-10),Face+Z*7.-A*9.,Push)+Y*(16.*FMath::Sin(UE_DOUBLE_PI*T)*Push);
            Hand[0]=At(37,-25.,-31.+17.*Back);
            Turn=-.29*Push+.15*Back;
            Lean=.32*Push;
            break;
        }
    }

    EBMCoilReach::FFrame R;
    R.Active=R.WorkHands=true;
    R.Ahead=R.Aim=X.InverseTransformVectorNoScale(A);
    R.Side=X.InverseTransformVectorNoScale(Y);
    R.Up=X.InverseTransformVectorNoScale(Z);
    R.Length=1.+(Length-1.)*Blend;
    R.Lean=Lean*Blend;
    R.Turn=FMath::Clamp(Turn+Yaw,-1.32,1.32)*Blend;
    for(int32 I=0;I<2;++I)
    {
        const FVector Grip=Hand[I]-Direction[I]*Distance[I];
        const FVector Shoulder=Chest+Y*(I?17.:-17.);
        const FVector Point=Track::Limit(H,Shoulder,Grip);
        const auto Across=FVector::VectorPlaneProject(Cross[I],Direction[I]).GetSafeNormal();
        if(Point.ContainsNaN() || Across.IsNearlyZero() || Across.ContainsNaN() ||
           Direction[I].IsNearlyZero()) return false;
        R.Wrist[I]=X.InverseTransformPosition(Point);
        R.Grip[I]=Blend;
        R.WorkPalm[I]=(X.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(Direction[I],Across).ToQuat()).GetNormalized();
    }
    Out=R;
    Frame=GFrameCounter;
    return true;
}

// Late game-thread pass. Follow the two evaluated palm centres rather
// than the ideal IK targets, including during an elastic arm extension.
bool FGesture::Present(AEBMCharacter& H,UStaticMeshComponent& Prop) const
{
    if(Frame!=GFrameCounter || Blend<.62 || !Body.IsValid() ||
       !Prop.IsRegistered() || !IsValid(Prop.GetStaticMesh())) return false;
    FVector P[2];
    for(int32 I=0;I<2;++I)
    {
        const auto Hand=Body->GetSocketLocation(Wrist[I]);
        const auto Middle=Body->GetSocketLocation(Fingers[I]);
        const double Span=FVector::Dist(Hand,Middle);
        if(Span<.05 || Span>34. || !FMath::IsFinite(Span)) return false;
        P[I]=FMath::Lerp(Hand,Middle,.72);
    }
    const auto Axis=(P[1]-P[0]).GetSafeNormal();
    const double Spread=FVector::Dist(P[0],P[1]);
    FVector OriginOfTool=P[1],Scale=FVector::OneVector;
    FQuat Facing=FQuat::Identity;
    if(Task==ETask::Chop)
    {
        if(Spread<12. || Spread>34. || FVector::DotProduct(Axis,Up)<.64) return false;
        OriginOfTool=P[0];
        Facing=FRotationMatrix::MakeFromZX(Axis,Along).ToQuat();
    }
    else if(Task==ETask::Sift || Task==ETask::Mill)
    {
        const double Span=Task==ETask::Sift?46.:38.;
        if(Spread<Span*.76 || Spread>Span*1.24 || FMath::Abs(FVector::DotProduct(Axis,Along))>.64)
            return false;
        OriginOfTool=(P[0]+P[1])*.5;
        Facing=FRotationMatrix::MakeFromYX(Axis,Along).ToQuat();
        Scale.Y=Spread/Span;
    }
    else if(Task==ETask::Assemble || Task==ETask::Retrieve)
        Facing=FRotationMatrix::MakeFromXZ(Along,Up).ToQuat();
    else return false;
    if(OriginOfTool.ContainsNaN() || !Facing.IsNormalized() || FVector::Dist(OriginOfTool,Origin)>351.)
        return false;
    const FTransform Final(Facing,OriginOfTool,Scale);
    // Hide a head that would cross a different wall or a guard. This
    // cannot accept a hit, validate a gather or cause a damage event.
    const FVector End=Task==ETask::Chop?FVector(14,0,47):Task==ETask::Retrieve?
        FVector(26,0,0):Task==ETask::Assemble?FVector(8,0,32):FVector(17,0,0);
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMToolSpace),false,&H);
    FHitResult Hit;
    if(H.GetWorld()->SweepSingleByChannel(Hit,OriginOfTool,Final.TransformPosition(End),FQuat::Identity,
        ECC_Pawn,FCollisionShape::MakeSphere(3.f),Q) && !Track::OwnsFace(Hit.GetActor(),Source.Get()) &&
        Hit.Time<.89f) return false;
    Prop.SetWorldTransform(Final);
    return true;
}
}
#endif

