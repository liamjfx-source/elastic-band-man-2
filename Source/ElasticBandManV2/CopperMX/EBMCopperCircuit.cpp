#include "EBMCopperMeet.h"
#include "Components/SplineComponent.h"

namespace EBMCopper
{
bool Surface(UWorld& World,const FVector& P,double Above,double Below,const AActor* Ignore,FHitResult& Hit)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMCopperSurface),false,Ignore);
    if(P.ContainsNaN() || !World.LineTraceSingleByChannel(Hit,P+FVector::UpVector*Above,
        P-FVector::UpVector*Below,ECC_Pawn,Q) || !Hit.IsValidBlockingHit())return false;
    const auto* Floor=Hit.GetComponent();
    return IsValid(Floor) && Floor->GetMobility()==EComponentMobility::Static &&
           !Floor->IsSimulatingPhysics() && Hit.ImpactNormal.Z>.812;
}

double FStrip::Difference(double A,double B) const
{
    const double D=A-B;
    return D>Length*.5?D-Length:D< -Length*.5?D+Length:D;
}

bool FStrip::Project(const FVector& Pos,FPoint& Out) const
{
    if(Pos.ContainsNaN() || Ground.Num()<Gates || Length<=0.)return false;
    double Best=FMath::Square(Width)+.01;
    bool Found=false;
    for(int32 I=0;I<Ground.Num();++I)
    {
        const FVector& A=Ground[I];
        const auto& B=Ground[(I+1)%Ground.Num()];
        const FVector Edge=B-A;
        const FVector XY(Edge.X,Edge.Y,0.);
        if(XY.SizeSquared()<1.)continue;
        const double T=FMath::Clamp(FVector::DotProduct(Pos-A,XY)/XY.SizeSquared(),0.,1.);
        const FVector At=A+Edge*T;
        const double D=FVector::DistSquared2D(Pos,At);
        if(D>=Best)continue;
        Best=D;
        Found=true;
        Out.P=At;
        Out.F=XY.GetSafeNormal();
        Out.S=(I+T)*Pitch;
        if(Out.S>=Length)Out.S=0.;
        Out.Side=FVector::DotProduct(FVector::CrossProduct(FVector::UpVector,Out.F),Pos-At);
    }
    return Found;
}
bool FStrip::AtStart(const AEBMCharacter& H) const
{
    FPoint P;
    if(!H.GetCapsuleComponent() || !Project(H.GetActorLocation(),P))return false;
    const double Before=Difference(0.,P.S);
    return Before>=30. && Before<=600. && FMath::Abs(P.Side)<Width*.9 &&
        FMath::Abs(H.GetActorLocation().Z-H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-P.P.Z)<75.;
}
bool FStrip::AtRamp(double S) const
{
    for(const double Crest:Ramps)
    {
        const double D=Difference(Crest,S);
        if(D>=-24. && D<=150.)return true;
    }
    return false;
}

bool FStrip::Survey(USplineComponent& Spline,double HalfWidth,const TArray<int32>& Lips)
{
    auto* W=Spline.GetWorld();
    const int32 Points=Spline.GetNumberOfSplinePoints();
    if(!W || !Spline.IsClosedLoop() || Points<8 || Points>256 ||
       !FMath::IsFinite(HalfWidth) || HalfWidth<220. || HalfWidth>600.)return false;
    Width=HalfWidth;
    Length=Spline.GetSplineLength();
    if(!FMath::IsFinite(Length) || Length<17000. || Length>52000.)return false;
    // Keep the signed circuit independent of how densely the artist drew it.
    const int32 Count=Gates*FMath::CeilToInt(Length/(Gates*84.));
    Pitch=Length/Count;
    Ground.Reserve(Count);
    for(int32 I=0;I<Count;++I)
    {
        const FVector Location=Spline.GetLocationAtDistanceAlongSpline(float(Pitch*I),ESplineCoordinateSpace::World);
        FHitResult Hit;
        if(!Surface(*W,Location,36.,210.,Spline.GetOwner(),Hit))return false;
        Ground.Add(Hit.ImpactPoint);
    }
    for(int32 I=0;I<Count;++I)
    {
        const FVector Step=Ground[(I+1)%Count]-Ground[I];
        if(Step.Size2D()<Pitch*.66 || Step.Size2D()>Pitch*1.27 ||
           FMath::Abs(Step.Z)>Step.Size2D()*.64)return false;
        // Avoid nearest-lane swaps across tight, overlapping hairpins.
        for(int32 J=I+1;J<Count;++J)
        {
            if(FMath::Abs(Difference(I*Pitch,J*Pitch))<Width*3.5)continue;
            if(FVector::DistSquared2D(Ground[I],Ground[J])<FMath::Square(2.*Width+20.))return false;
        }
    }
    for(int32 K=0;K<Gates;++K)
    {
        const int32 I=K*(Count/Gates);
        Gate[K].P=Ground[I];
        Gate[K].F=(Ground[(I+1)%Count]-Ground[(I+Count-1)%Count]).GetSafeNormal2D();
        Gate[K].S=I*Pitch;
        if(Gate[K].F.IsNearlyZero())return false;
    }
    if(Lips.IsEmpty() || Lips.Num()>12)return false;
    for(int32 Key:Lips)
    {
        if(Key<0 || Key>=Points)return false;
        const double Crest=Spline.GetDistanceAlongSplineAtSplinePoint(Key);
        if(!FMath::IsFinite(Crest) || Crest<685. || Crest>Length-1400.)return false;
        for(double Other:Ramps)if(FMath::Abs(Difference(Other,Crest))<1600.)return false;
        const int32 I=FMath::RoundToInt(Crest/Pitch)%Count;
        const double Rise=Ground[I].Z-Ground[(I+Count-3)%Count].Z;
        if(Rise<19.)return false;
        Ramps.Add(Crest);
    }
    return true;
}
}
