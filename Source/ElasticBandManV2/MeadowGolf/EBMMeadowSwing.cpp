#include "EBMMeadowRound.h"
#include "../CoilStretch/CoilStretchPose.h"
#include "../EBMCoilAnim.h"
#include "CoreGlobals.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMMeadow
{
bool FRound::Match(AEBMCharacter& H) const
{
    auto* G=UEBMJourney::Find(H);
    return Owner.IsValid() && Hero.Get()==&H && G && G->Writable() && Session.IsValid() &&
        G->Ticket().Session==Session && H.GetNetMode()==NM_Standalone && H.HasAuthority();
}
void FRound::Reset()
{
    Index=INDEX_NONE;
    Shots=Aim=0;
    Stage=EPlay::Waiting;
    LastPress=Presented=MAX_uint64;
    StruckAt=SwingAt=-1.;
    bScored=false;
    Path.Reset();
}
void FRound::Begin(int32 I)
{
    Reset();
    Index=I;
    Ball=Lie=Courses[I].Tee;
    Stage=EPlay::Rest;
}
int32 FRound::Nearest(const AEBMCharacter& H) const
{
    int32 Found=INDEX_NONE;
    for(int32 I=0;I<3;++I)
    {
        if(!Courses[I].Ready() || FVector::Dist(H.GetActorLocation(),Courses[I].Tee)>305.)continue;
        if(Found!=INDEX_NONE)return INDEX_NONE;
        Found=I;
    }
    return Found;
}

bool FRound::Address(AEBMCharacter& H) const
{
    if(!Match(H) || Index<0 || Index>=3 || !InPlay(Ball) || Shots>=Limit ||
       !EBMBook::Ready(H) || !UEBMCoilAnim::Find(H) || H.bIsCrouched || H.ReachHand.Active() ||
       H.Swing.Active() || H.IsPlayingRootMotion() || !AEBMController::CanFreeSwing(H))return false;
    const auto* PC=Cast<APlayerController>(H.GetController());
    const auto* M=H.GetCharacterMovement();
    if(!PC || PC->IsMoveInputIgnored() || PC->IsLookInputIgnored() || !M ||
       !M->CurrentFloor.IsWalkableFloor() || !M->CurrentFloor.HitResult.GetComponent() ||
       M->CurrentFloor.HitResult.GetComponent()->GetMobility()!=EComponentMobility::Static)return false;
    const FVector Feet=M->CurrentFloor.HitResult.ImpactPoint;
    const double Reach=FVector::Dist2D(Feet,Ball);
    if(Reach<51. || Reach>239. || FMath::Abs(Feet.Z-Ball.Z)>53.)return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMMeadowAddress),false,&H);
    Q.AddIgnoredActor(Owner.Get());
    const FVector High=Ball+FVector::UpVector*Grip;
    return !H.GetWorld()->SweepTestByChannel(Feet+FVector::UpVector*98.,High,FQuat::Identity,
        ECC_Pawn,FCollisionShape::MakeSphere(7.f),Q);
}

double FRound::Strength(double Now) const
{
    return .5-.5*FMath::Cos(UE_DOUBLE_PI*(Now-MeterAt)/1.65);
}
void FRound::Cancel()
{
    if(Stage==EPlay::Meter || Stage==EPlay::Swing)Stage=EPlay::Rest;
    StruckAt=SwingAt=-1.;
    Presented=MAX_uint64;
}
void FRound::Press(AEBMCharacter& H)
{
    if(LastPress==GFrameCounter || !Address(H) ||
        (Stage!=EPlay::Rest && Stage!=EPlay::Meter))return;
    LastPress=GFrameCounter;
    StruckAt=SwingAt=-1.;
    Presented=MAX_uint64;
    const double Now=H.GetWorld()->GetTimeSeconds();
    if(!Easy && Stage==EPlay::Rest)
    {
        MeterAt=Now;
        Stage=EPlay::Meter;
        return;
    }
    Level=Easy?.5:Strength(Now);
    if(!Easy && FMath::Abs(Level-.5)<.095)Level=.5;
    Forward=(Courses[Index].Hole-Ball).GetSafeNormal2D().RotateAngleAxis(Aim*5.,FVector::UpVector);
    if(Forward.IsNearlyZero())return;
    Stand=H.GetActorLocation();
    SwingAt=Now;
    StruckAt=-1.;
    Stage=EPlay::Swing;
}

static double Ease(double F)
{
    const double T=FMath::Clamp(F,0.,1.);
    return T*T*(3.-2.*T);
}
bool FRound::Pose(AEBMCharacter& H,USkeletalMeshComponent& Body,EBMCoilReach::FFrame& Out)
{
    if(SwingAt<0. || !Match(H) || H.GetMesh()!=&Body || !Body.GetSkeletalMeshAsset() ||
       !EBMBook::Ready(H) || FVector::DistSquared(Stand,H.GetActorLocation())>64.)return false;
    const double Now=H.GetWorld()->GetTimeSeconds();
    const bool Before=Stage==EPlay::Swing;
    const double T=Before?Now-SwingAt:Now-StruckAt;
    if(T<0. || (Before && (T>Impact+.38 || !Address(H))) ||
        (!Before && (StruckAt<0. || T>.43)))return false;
    const FTransform X=Body.GetComponentTransform();
    if(X.ContainsNaN() || !X.GetScale3D().Equals(FVector::OneVector,.02))return false;
    const FVector Z=FVector::UpVector;
    const FVector Y=FVector::CrossProduct(Z,Forward);
    const double Short=(FVector::Dist2D(Before?Ball:Lie,Courses[Index].Hole)<=1200.) ? .46:1.;
    const double Angle=(Before?Ease(T/.32)-Ease((T-.32)/(Impact-.32)):-Ease(T/.29))*
        Short*(.81+.59*Level);
    const double Weight=Before?Ease(T/.14):1.-Ease((T-.27)/.16);
    if(Weight<.001)return false;
    const FVector Centre=(Before?Ball:Lie)+Z*Grip;
    const FQuat Q=(FQuat(Y,Angle)*FRotationMatrix::MakeFromXZ(Forward,Z).ToQuat()).GetNormalized();
    Club=FTransform(Q,Centre);
    const FVector Rail=Q.GetAxisZ();
    const FVector Head=Club.TransformPosition(FVector(0.,0.,-Grip));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMMeadowClub),false,&H);
    Query.AddIgnoredActor(Owner.Get());
    if(H.GetWorld()->SweepTestByChannel(Centre,Head,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeSphere(2.4f),Query))return false;
    EBMCoilReach::FFrame Frame;
    Frame.Active=Frame.WorkHands=true;
    const FVector Facing=H.GetActorForwardVector().GetSafeNormal2D();
    const FVector Toward=(Centre-Stand).GetSafeNormal2D();
    Frame.Ahead=Frame.Aim=X.InverseTransformVectorNoScale(Facing);
    Frame.Side=X.InverseTransformVectorNoScale(FVector::CrossProduct(Z,Facing));
    Frame.Up=X.InverseTransformVectorNoScale(Z);
    Frame.Length=1.-.045*Weight;
    Frame.Lean=.20*Weight;
    Frame.Turn=FMath::Clamp(FMath::Atan2(FVector::CrossProduct(Facing,Toward).Z,
        FVector::DotProduct(Facing,Toward))+.24*Angle,-1.21,1.21)*Weight;
    const auto& Skeleton=Body.GetSkeletalMeshAsset()->GetRefSkeleton();
    for(int32 I=0;I<2;++I)
    {
        const int32 Id=Skeleton.FindBoneIndex(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        if(Id<0)return false;
        const double D=Skeleton.GetRefBonePose()[Id].GetTranslation().Size()*.72;
        if(!FMath::IsFinite(D) || D<.05 || D>26.)return false;
        Hands[I]=Centre+Rail*(I?-7.:7.);
        const FVector Dir=(Toward*.78-Z*.55+Y*(I?-.18:.18)).GetSafeNormal();
        const FVector Across=FVector::VectorPlaneProject(Rail*(I?1.:-1.),Dir).GetSafeNormal();
        if(Across.IsNearlyZero())return false;
        Frame.Wrist[I]=X.InverseTransformPosition(Hands[I]-Dir*D);
        Frame.Grip[I]=Weight;
        Frame.WorkPalm[I]=(X.GetRotation().Inverse()*FRotationMatrix::MakeFromXY(Dir,Across).ToQuat()).GetNormalized();
    }
    if(Weight>.98)Presented=GFrameCounter;
    Out=Frame;
    return true;
}
bool FRound::Contact(USkeletalMeshComponent& Body,FTransform& Result) const
{
    if(Presented!=GFrameCounter)return false;
    FVector Points[2];
    for(int32 I=0;I<2;++I)
    {
        const FVector Palm=Body.GetSocketLocation(I?TEXT("hand_r"):TEXT("hand_l"));
        const FVector Middle=Body.GetSocketLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
        Points[I]=FMath::Lerp(Palm,Middle,.72);
        if(Points[I].ContainsNaN() || !Points[I].Equals(Hands[I],3.6))return false;
    }
    const FVector Axis=(Points[0]-Points[1]).GetSafeNormal();
    if(FVector::DotProduct(Axis,Club.GetRotation().GetAxisZ())<.987)return false;
    Result=FTransform(FRotationMatrix::MakeFromZX(Axis,Forward).ToQuat(),.5*(Points[0]+Points[1]));
    return !Result.ContainsNaN();
}
}
