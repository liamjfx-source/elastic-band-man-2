#include "EBMSpoolBuddy.h"
#include "../EBMWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMBobbin
{
enum EPart : int32
{
    Drum, Mask, Iris, Leaf, Gauge, LSpring, RSpring, LGlove, RGlove,
    LPiston, RPiston, LHeel, RHeel, LPad, RPad, Total
};
constexpr const TCHAR* Shapes[]={
    TEXT("Drum"),TEXT("Mask"),TEXT("Iris"),TEXT("Leaf"),TEXT("Gauge"),
    TEXT("Spring"),TEXT("Spring"),TEXT("Glove"),TEXT("Glove"),
    TEXT("Piston"),TEXT("Piston"),TEXT("Heel"),TEXT("Heel"),TEXT("Pad"),TEXT("Pad")};
static_assert(UE_ARRAY_COUNT(Shapes)==Total);

bool Admitted(AEBMNode& N)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("EBMSpoolBuddy")) ||
       !N.GetWorld() || !N.HasAuthority() || N.GetNetMode()!=NM_Standalone ||
       N.Kind!=EEBMKind::Enemy || N.Level!=1 || !N.bHasHome || N.HP<=0 || N.bDepleted ||
       !N.ActorHasTag(TEXT("EBM_BOUND=encounter.spawn")) ||
       !N.Label.Equals(TEXT("Failed Experiment - Lv 1"),ESearchCase::CaseSensitive) ||
       !N.Shape || N.GetRootComponent()!=N.Shape.Get() || !N.Shape->GetStaticMesh() ||
       !N.Shape->IsRegistered() || !N.Shape->IsVisible() || !N.Shape->IsQueryCollisionEnabled() ||
       N.Shape->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
       N.Shape->GetStaticMesh()->GetPathName()!=TEXT("/Engine/BasicShapes/Cube.Cube") ||
       !N.GetActorScale3D().Equals(FVector(1.,1.,1.8),.01)) return false;
    return true;
}

bool FRobot::Ready() const
{
    if(!Loaded || Parts.Num()!=Total) return false;
    for(const auto& Slot:Parts)
        if(!Slot.IsValid() || !Slot->IsRegistered() || !Slot->GetStaticMesh()) return false;
    return true;
}

bool FRobot::Fit(AEBMNode& N,USceneComponent& Body)
{
    if(!Admitted(N)) return false;
    for(int32 J=0;J<Total;++J)
    {
        const auto Path=FString::Printf(TEXT("/Game/Generated/SpoolBuddy/B01/SM_%s.SM_%s"),Shapes[J],Shapes[J]);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);
        if(!IsValid(Asset) || Asset->GetPathName()!=Path || !Asset->GetMaterial(0) ||
           Asset->GetBounds().BoxExtent.GetMin()<=0.) return false;
        auto* Part=NewObject<UStaticMeshComponent>(&N,NAME_None,RF_Transient);
        N.AddInstanceComponent(Part);
        Parts.Add(Part);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetupAttachment(&Body);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(J==Drum || J==Mask || J==LPad || J==RPad);
        Part->SetStaticMesh(Asset);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        if(!Part->IsRegistered() || Part->GetStaticMesh()!=Asset) return false;
    }
    Loaded=true;
    return Ready();
}

void FRobot::Clear()
{
    Loaded=false;
    for(auto& Part:Parts) if(Part.IsValid()) Part->DestroyComponent();
    Parts.Reset();
}

void FRobot::Rest()
{
    Last=Started=-1.;
    for(auto& Part:Parts) if(Part.IsValid() && Part->IsVisible()) Part->SetVisibility(false);
}

static FTransform Ground(AEBMNode& N,AEBMCharacter* H,const FTransform& Body,int32 Side,const FVector& Lead)
{
    const FVector Predicted=Body.TransformPosition(FVector(1.,Side?20.:-20.,-90.))+Lead;
    const FVector Z=FVector::UpVector;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMBobbinFoot),false,&N);
    if(H) Q.AddIgnoredActor(H);
    FHitResult T;
    if(N.GetWorld()->LineTraceSingleByChannel(T,Predicted+Z*57.,Predicted-Z*51.,ECC_Pawn,Q) &&
       T.IsValidBlockingHit() && T.ImpactNormal.Z>.72 && T.GetComponent() &&
       T.GetComponent()->GetMobility()==EComponentMobility::Static)
    {
        const auto Align=FRotationMatrix::MakeFromZX(T.ImpactNormal,Body.GetRotation().GetAxisX());
        return FTransform(Align.ToQuat(),T.ImpactPoint+T.ImpactNormal*.5);
    }
    // Current footprint only. Never settle on the player or a passing lift.
    return FTransform(Body.GetRotation(),Predicted);
}

double FRobot::Plant(AEBMNode& N,AEBMCharacter* H,const FTransform& Body,double Now)
{
    const FVector Here=Body.GetLocation();
    const auto Delta=Here-Before;
    Before=Here;
    const double Dt=Now-Last;
    const bool Reset=Last<0. || Dt<=0. || Dt>.24 || Delta.SizeSquared()>78.*78.;
    Last=Now;
    if(Reset)
    {
        Started=-1.;
        for(int32 I=0;I<2;++I) Foot[I]=Ground(N,H,Body,I,FVector::ZeroVector);
        return 0.;
    }
    if(Started<0.)
    {
        double Farthest=10.5;
        int32 Pick=INDEX_NONE;
        for(int32 I=0;I<2;++I)
        {
            const FVector Want=Body.TransformPosition(FVector(1.,I?20.:-20.,-90.));
            const double Error=FVector::Dist2D(Foot[I].GetLocation(),Want);
            if(Error>Farthest) {Farthest=Error;Pick=I;}
        }
        if(Pick==INDEX_NONE) return 0.;
        Stepping=Pick;
        From=Foot[Pick];
        const auto Velocity=(Delta/Dt).GetClampedToMaxSize2D(184.);
        To=Ground(N,H,Body,Pick,FVector(Velocity.X,Velocity.Y,0.)*.176);
        Started=Now;
    }
    const double T=FMath::Clamp((Now-Started)/.166,0.,1.);
    const double Swing=FMath::Sin(T*UE_DOUBLE_PI);
    const double Alpha=T*T*(3.-2.*T);
    const FVector P=FMath::Lerp(From.GetLocation(),To.GetLocation(),Alpha)+FVector(0.,0.,Swing*11.);
    const auto FootAngle=FQuat::Slerp(From.GetRotation(),To.GetRotation(),Alpha);
    Foot[Stepping]=FTransform(FootAngle*FQuat(FVector::RightVector,-.19*Swing),P);
    if(T>=1.) Started=-1.;
    return Stepping?Swing:-Swing;
}

static FTransform Connect(const FVector& A,const FVector& B,double Roll)
{
    // The spring and both struts are built on the positive one-metre X axis.
    const auto D=B-A;
    const auto R=D.IsNearlyZero()?FQuat::Identity:FRotationMatrix::MakeFromX(D).ToQuat();
    return FTransform(R*FQuat(FVector::ForwardVector,Roll),A,FVector(FMath::Max(1.,D.Size())*.01,1.,1.));
}

void FRobot::Perform(AEBMNode& N,AEBMCharacter* H,const FTransform& Frame,const FVector& Aim,
    bool Alert,bool Left,double Now,double Pull,double Hit,double Recoil,double Flinch,double Wind)
{
    if(!Ready() || Frame.ContainsNaN() || !FMath::IsFinite(Now)) {Rest();return;}
    const double Swing=Plant(N,H,Frame,Now);
    const double Side=Left?-1.:1.;
    const double Bob=FMath::Sin(3.7*Now);
    const double Bank=4.*Swing+5.*Side*(Pull-Hit)-2.*Bob;
    const double Turn=Side*(Hit*18.-Pull*27.);
    const double Z=2.5*Bob+3.2*FMath::Abs(Swing)-8.*Pull+5.*Hit-3.*Recoil;
    FTransform X[Total];
    X[Drum]=FTransform(FRotator(11.*Pull-11.*Hit+8.*Flinch,Turn,Bank),
        FVector(3.+8.*Hit-5.*Pull-9.*Flinch,0.,Z-7.))*Frame;
    X[Mask]=FTransform(FRotator(-3.*Bob-7.*Flinch,Alert?-.55*Turn:18.*FMath::Sin(Now*1.7),-Bank*.6),
        FVector(2.,0.,42.-3.*Pull))*X[Drum];
    // Slide the aperture around its neutral pivot. A hit retracts the
    // shutters. The leaf is a wound rotor, accelerating before contact.
    const double Quiet=FMath::SmoothStep(.93,.998,FMath::Cos(Now*1.85));
    const double Blink=FMath::Max(FMath::Abs(Flinch),Quiet*(1.-Wind));
    X[Iris]=FTransform(FQuat::Identity,FVector(29.3,0.,1.),FVector(1.,1.,1.-.87*Blink))*X[Mask];
    X[Leaf]=FTransform(FRotator(0.,FMath::Fmod(Now*53.+Wind*720.,360.),7.*Bob+14.*Recoil),
        FVector(-4.,0.,25.))*X[Mask];
    X[Gauge]=FTransform(FQuat(FVector::ForwardVector,-1.15+2.3*Wind+.10*Bob),
        FVector(28.,0.,0.))*X[Drum];

    for(int32 I=0;I<2;++I)
    {
        const double S=I?1.:-1.;
        const bool Striking=I==int32(!Left);
        const FVector Shoulder=X[Drum].TransformPosition(FVector(-2.,S*29.,12.));
        const double Draw=Striking?Pull:.25*Pull;
        const FVector AtRest=X[Drum].TransformPosition(FVector(16.+S*Swing*11.-38.*Draw-6.*Recoil,
            S*(38.+5.*Draw),-16.+29.*Draw+4.*FMath::Sin(4.*Now+I*UE_DOUBLE_PI)));
        const FVector Palm=Hit>.0001 && Striking?
            FMath::Lerp(AtRest,Aim-Frame.GetRotation().GetAxisX()*11.,Hit):AtRest;
        X[LSpring+I]=Connect(Shoulder,Palm,S*Wind*1.8);
        auto Punch=X[Drum].GetRotation();
        if(Striking && Hit>.0001 && !(Palm-Shoulder).IsNearlyZero())
            Punch=FQuat::Slerp(Punch,FRotationMatrix::MakeFromX(Palm-Shoulder).ToQuat(),Hit);
        X[LGlove+I]=FTransform(Punch*FQuat(FVector::ForwardVector,S*(.38+.48*Draw)),Palm);

        const auto Hip=X[Drum].TransformPosition(FVector(0.,S*15.,-22.));
        const auto Ankle=Foot[I].TransformPosition(FVector(-3.,0.,12.5));
        const auto Knee=FMath::Lerp(Hip,Ankle,.53)+Frame.GetRotation().RotateVector(
            FVector(13.+Pull*5.+3.*FMath::Abs(Swing),S*3.,1.5));
        X[LPiston+I]=Connect(Hip,Knee,0.);
        X[LHeel+I]=Connect(Knee,Ankle,0.);
        X[LPad+I]=Foot[I];
    }
    for(auto& Motion:X) if(Motion.ContainsNaN()){Rest();return;}
    for(int32 I=0;I<Total;++I)
    {
        auto* Show=Parts[I].Get();
        Show->SetWorldTransform(X[I]);
        if(!Show->IsVisible()) Show->SetVisibility(true);
    }
}
}

