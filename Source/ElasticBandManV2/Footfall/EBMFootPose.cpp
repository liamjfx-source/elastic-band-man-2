#include "EBMFootfall.h"
#include "Math/RotationMatrix.h"

namespace EBMFootPose
{
enum EPart : int32 { Face0=0,Coat0=4,Thigh=8,Shin=9,Upper=10,Forearm=11,Glove=12,Shoe=13 };

double Ease(double T)
{
    T=FMath::Clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}

// The ankle moves back exactly one world centimetre per centimetre of
// forward travel during support. Match its velocity on takeoff and landing.
FVector Sole(double Phase,double S,double Blend,double& Toe)
{
    constexpr double Stance=.54,Stride=110.,Half=Stride*Stance*.5;
    const double Swing=(Phase-Stance)/(1.-Stance);
    const double Arc=Swing>0.?FMath::Sin(UE_DOUBLE_PI*Swing):0.;
    const double Front=Half-Stride*Phase+(Swing>0.?Stride*Ease(Swing):0.);
    Toe=Blend*Arc*(Swing-.64)*44.;
    return FVector(FMath::Lerp(S*2.,Front,Blend),S*9.1,8.+Blend*Arc*Arc*10.);
}

// A single analytic hinge. Put the bend on the preferred side of the
// limb axis. Clamp reach before solving so no knee turns inside out.
FVector Hinge(const FVector& Start,FVector& End,double A,double B,const FVector& Bend)
{
    const FVector D=End-Start;
    const double L=FMath::Clamp(D.Size(),FMath::Abs(A-B)+.02,A+B-.02);
    const FVector Axis=D.GetSafeNormal();
    End=Start+Axis*L;
    FVector Side=FVector::VectorPlaneProject(Bend,Axis).GetSafeNormal();
    if(Side.IsNearlyZero()) Side=FVector::VectorPlaneProject(FVector::RightVector,Axis).GetSafeNormal();
    const double Run=(L*L+A*A-B*B)/(2.*L);
    return Start+Axis*Run+Side*FMath::Sqrt(FMath::Max(0.,A*A-Run*Run));
}
}

void UEBMFootfall::Pose(const FWalker& W,double Now)
{
    using namespace EBMFootPose;
    const double Blend=Ease(W.Speed/85.);
    const double Step=2.*UE_DOUBLE_PI*W.Phase;
    const double Tide=FMath::Sin(2.1*Now+.06*W.Length);
    const double H=89.7-1.17*Blend*FMath::Cos(2.*Step)+.16*Tide*(1.-Blend);
    const FVector Belt(0.,-1.55*Blend*FMath::Sin(Step),H);
    const FTransform Model(FRotator(0.,W.Heading,0.),W.Feet(),FVector(W.Scale));
    const FRotator Chest(-3.4*Blend,5.2*Blend*FMath::Cos(Step)+W.Look*.22,1.5*Blend*FMath::Sin(Step));
    const FTransform Jacket(Chest,Belt);
    Batch[Coat0+W.Coat].Add(Jacket*Model);
    Batch[Face0+W.Face].Add(FTransform(FRotator(1.7*Tide+2.6*Blend,W.Look*.78,.71*Tide),
        FVector(.17,0.,52.+.21*Tide))*Jacket*Model);
    auto Bone=[&](int32 Slot,FVector A,FVector B)
    {
        const FVector Direction=A-B;
        const FVector Ref=FMath::Abs(Direction.GetSafeNormal().X)>.95?FVector::RightVector:FVector::ForwardVector;
        const FTransform Part(FRotationMatrix::MakeFromZX(Direction,Ref).ToQuat(),A);
        Batch[Slot].Add(Part*Model);
        return Part.GetRotation();
    };
    for(const double S:{-1.,1.})
    {
        const double Phase=FMath::Fmod(W.Phase+(S>0.?.5:0.),1.);
        double Pitch=0.;
        FVector Foot=Sole(Phase,S,Blend,Pitch);
        const FVector Hip=Belt+FVector(0.,S*8.52,0.);
        const FVector Knee=Hinge(Hip,Foot,43.5,44.5,FVector(1.,S*.03,0.));
        Bone(Thigh,Hip,Knee);
        Bone(Shin,Knee,Foot);
        Batch[Shoe].Add(FTransform(FRotator(Pitch,S*4.,0.),Foot)*Model);

        const FVector Shoulder=Jacket.TransformPosition(FVector(0.,S*19.4,41.7));
        FVector Wrist=Shoulder+FVector(5.-.67*Foot.X,6.3*S,-50.4+.024*Foot.X*Foot.X*.36);
        const double Greet=S>0.?Ease(W.Wave/.32)*Ease((2.03-W.Wave)/.4):0.;
        Wrist=FMath::Lerp(Wrist,Shoulder+FVector(22.,23.+8.4*FMath::Sin(11.*W.Wave),24.),Greet);
        const FVector Pole=FMath::Lerp(FVector(-1.,S*.29,-.25),FVector(-.4,1.,-1.),Greet);
        const FVector Elbow=Hinge(Shoulder,Wrist,30.,25.,Pole);
        Bone(Upper,Shoulder,Elbow);
        const FQuat Q=Bone(Forearm,Elbow,Wrist);
        Batch[Glove].Add(FTransform(Q,Wrist)*Model);
    }
}
