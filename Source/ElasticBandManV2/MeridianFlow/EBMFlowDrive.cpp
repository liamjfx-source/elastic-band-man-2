#include "EBMMeridianFlow.h"
#include "../Meridian/EBMMeridianCar.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

namespace EBMFlowRoad
{
struct FPoint
{
    int32 X,Y;
    FVector P() const {return FVector(double(X),double(Y),83.);}
};
struct FRing { const FPoint* Path; int32 Num; double Offset; };
struct FZone { FPoint At; int32 Mask; bool bCrosswalk; };
#include "EBMFlowStreets.inl"

bool Twin(int32 Mask) {return (Mask & (Mask-1))!=0;}

FVector Left(const FVector& Axis)
{
    // In Unreal local +Y is the right-hand side of a +X heading.
    return FVector(Axis.Y,-Axis.X,0.).GetSafeNormal();
}

double StoppingSpeed(double Room)
{
    return FMath::Sqrt(2.*355.*FMath::Max(0.,Room));
}
}

double UEBMMeridianFlow::FLane::Along(double From,double To) const
{
    return To>=From?To-From:Run.Last()-From+To;
}

FTransform UEBMMeridianFlow::FLane::Sample(double Arc) const
{
    int32 L=0,R=Run.Num()-1;
    while(R-L>1)
    {
        const int32 K=(L+R)/2;
        if(Run[K]<=Arc) L=K;
        else R=K;
    }
    const double U=(Arc-Run[L])/(Run[R]-Run[L]);
    const int32 N=Points.Num()-1;
    const FVector In=Points[R]-Points[(L+N-1)%N];
    const FVector Out=Points[(R+1)%N]-Points[L];
    return FTransform(FMath::Lerp(In.GetSafeNormal(),Out.GetSafeNormal(),U).Rotation(),
                      FMath::Lerp(Points[L],Points[R],U));
}

bool UEBMMeridianFlow::MatchSurvey(const FTransform& Origin,const TArray<FMeridianStop>& Stops,
                                  const TArray<FMeridianRoadNode>& Network)
{
    using namespace EBMFlowRoad;
    if(Stops.Num()!=int32(UE_ARRAY_COUNT(Courts)) || Network.IsEmpty()) return false;
    for(int32 I=0;I<Stops.Num();++I)
    {
        const FVector Local=Origin.InverseTransformPosition(Stops[I].Street);
        if(Local.ContainsNaN() || FMath::Abs(Local.Z)>1. || FVector::Dist2D(Local,Courts[I].P())>1.) return false;
    }
    // The host graph retains the surveyed knots and subdivides edges at 8 m.
    // Its centimetre noding can round a half-centimetre tie either way.
    TSet<FIntPoint> Nodes;
    for(const auto& Node:Network)
    {
        const FVector Local=Origin.InverseTransformPosition(Node.Point);
        if(Local.ContainsNaN() || FMath::Abs(Local.Z)>1.) return false;
        Nodes.Add(FIntPoint(FMath::RoundToInt(Local.X),FMath::RoundToInt(Local.Y)));
    }
    for(const FRing& Ring:Rings)
    for(int32 I=0;I<Ring.Num;++I)
    {
        const FPoint& P=Ring.Path[I];
        bool Found=false;
        for(int32 X=-1;X<=1 && !Found;++X)
        for(int32 Y=-1;Y<=1 && !Found;++Y)
            Found=Nodes.Contains(FIntPoint(P.X+X,P.Y+Y));
        if(!Found) return false;
    }
    return true;
}

bool UEBMMeridianFlow::MakeLanes(double Density)
{
    using namespace EBMFlowRoad;
    Priority.SetNum(UE_ARRAY_COUNT(Junctions));
    FRandomStream Rng(2526104);
    for(const FRing& Ring:Rings)
    for(const int32 Dir:{1,-1})
    {
        const int32 Index=Lanes.Num();
        FLane& Path=Lanes.AddDefaulted_GetRef();
        Path.Road=Index/2;
        // Offset each side along its own left normal. Cubic centres remove
        // kinks between the original 10-15 m road samples. Actual distance
        // is measured separately in each lane, including the seam.
        auto Pt=[&](int32 I){return Ring.Path[(2*Ring.Num+I*Dir)%Ring.Num].P();};
        auto Add=[&](const FVector& P)
        {
            const double Length=Path.Points.IsEmpty()?0.:Path.Run.Last()+FVector::Dist(P,Path.Points.Last());
            if(!Path.Run.IsEmpty() && Length-Path.Run.Last()<.05) return;
            Path.Points.Add(P);
            Path.Run.Add(Length);
        };
        for(int32 I=0;I<Ring.Num;++I)
        {
            const FVector A=Pt(I-1),B=Pt(I),C=Pt(I+1),D=Pt(I+2);
            const FVector T0=(C-A)*.5,T1=(D-B)*.5;
            for(int32 K=0;K<8;++K)
            {
                const double U=K/8.,Q=U*U;
                const FVector Centre=B+(C-B)*(Q*(3.-2.*U))+T0*(U*(1.-U)*(1.-U))+T1*(Q*(U-1.));
                const FVector Heading=(C-B)*(6.*U*(1.-U))+T0*(1.-4.*U+3.*Q)+T1*(3.*Q-2.*U);
                if(Heading.IsNearlyZero()) return false;
                Add(Centre+Left(Heading)*Ring.Offset);
            }
        }
        if(Path.Points.Num()<4) return false;
        const FVector End=Path.Points[0];
        Add(End);
        const double Length=Path.Run.Last();
        if(Length<10000. || !End.Equals(Path.Points.Last(),.01)) return false;
        const int32 N=FMath::Clamp(FMath::RoundToInt(Length*Density/10400.),1,32);
        const int32 First=Cars.Num();
        const double Phase=Rng.FRandRange(.18f,.75f);
        for(int32 I=0;I<N;++I)
        {
            FCar& Car=Cars.AddDefaulted_GetRef();
            Car.Path=Index;
            Car.Leader=First+(I+1)%N;
            Car.Arc=Length*(I+Phase+Rng.FRandRange(-.13f,.13f))/N;
            Car.Pose=Path.Sample(Car.Arc);
            // Start clear of the shared junction. Otherwise two streams
            // could both claim to have entered before the first update.
            for(const auto& Zone:Junctions)
            {
                if(!Twin(Zone.Mask) || !(Zone.Mask&(1<<Path.Road))) continue;
                if(FVector::DistSquared(Car.Pose.GetLocation(),Zone.At.P())<1340.*1340.)
                {
                    Car.Arc=FMath::Fmod(Car.Arc+2850.,Length);
                    Car.Pose=Path.Sample(Car.Arc);
                }
            }
            Car.Cruise=Rng.FRandRange(754.f,971.f);
            Car.Speed=340.;
        }
    }
    return true;
}

// Physical contacts take precedence over the baked centreline. Stop for a
// blocking vehicle, pawn, prop or a streamed-out piece of the platform.
void UEBMMeridianFlow::Probe(FCar& Car)
{
    const FTransform Pose=Car.Pose*GetOwner()->GetActorTransform();
    const FVector O=Pose.GetLocation(),F=Pose.GetUnitAxis(EAxis::X);
    Car.bGround=false;
    Car.Room=0.;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EBMFlowPath),false);
    FHitResult Hit;
    bool bFullRoad=false;
    for(const double Step:{-145.,145.,640.})
    {
        const FVector P=O+F*Step;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,40.),P-FVector(0,0,112.),
             ECC_Vehicle,Query) || !Hit.IsValidBlockingHit() || !Hit.GetComponent() ||
             Hit.GetComponent()->GetMobility()!=EComponentMobility::Static ||
             Hit.ImpactNormal.Z<.98 || FMath::Abs(Hit.ImpactPoint.Z-(P.Z-83.))>4.)
        {
            if(Step<200.) return;
            break;
        }
        if(Step==145.) Car.bGround=true;
        if(Step==640.) bFullRoad=true;
    }
    const FCollisionShape Body=FCollisionShape::MakeBox(FVector(238.,112.,72.));
    Car.Room=bFullRoad?2400.:0.;
    for(const ECollisionChannel Channel:{ECC_Vehicle,ECC_Pawn})
    {
        if(!GetWorld()->SweepSingleByChannel(Hit,O,O+F*2400.,Pose.GetRotation(),Channel,Body,Query))
            continue;
        if(Hit.bStartPenetrating || Hit.Distance<1.f)
        {
            Car.Room=0.;
            Car.bGround=false;
            return;
        }
        Car.Room=FMath::Min(Car.Room,FMath::Max(0.,double(Hit.Distance)-195.));
    }
}

void UEBMMeridianFlow::Step(double Seconds,const FVector& Eye)
{
    using namespace EBMFlowRoad;
    // Reserve a shared crossing for the ring with traffic already in the
    // junction, then the nearest approach. Both opposing lanes may pass.
    for(FPriority& Entry:Priority) Entry=FPriority{};
    for(const FCar& Car:Cars)
    {
        const int32 Road=Lanes[Car.Path].Road;
        for(int32 J=0;J<Priority.Num();++J)
        {
            const auto& Zone=Junctions[J];
            if(!(Zone.Mask&(1<<Road)) || !Twin(Zone.Mask)) continue;
            const FVector D=Zone.At.P()-Car.Pose.GetLocation();
            const double Dist=D.SizeSquared();
            if(Dist>3300.*3300.) continue;
            const bool Inside=Dist<1070.*1070.;
            if(!Inside && FVector::DotProduct(D,Car.Pose.GetUnitAxis(EAxis::X))<0.) continue;
            auto& Win=Priority[J];
            if((Inside && !Win.bOccupied) || (Inside==Win.bOccupied && Dist<Win.Distance))
                Win={Road,Dist,Inside};
        }
    }
    for(FCar& Car:Cars)
    {
        const FLane& Path=Lanes[Car.Path];
        const FVector P=Car.Pose.GetLocation();
        const bool Local=FVector::DistSquared(P,Eye)<FMath::Square(bReduced?14300.:24200.);
        Car.ProbeIn-=Seconds;
        if(Local && Car.ProbeIn<=0.)
        {
            Probe(Car);
            Car.ProbeIn=bReduced?.15:.10;
        }
        if(!Local) {Car.ProbeIn=0.;Car.bGround=false;Car.Room=4000.;}
        double Room=Car.Room;
        const FCar& Ahead=Cars[Car.Leader];
        if(&Car!=&Ahead) Room=FMath::Min(Room,Path.Along(Car.Arc,Ahead.Arc)-690.);
        double MaxSpeed=Car.Cruise;
        const FVector Forward=Car.Pose.GetUnitAxis(EAxis::X);
        for(int32 J=0;J<Priority.Num();++J)
        {
            const auto& Zone=Junctions[J];
            if(!(Zone.Mask&(1<<Path.Road))) continue;
            const FVector D=Zone.At.P()-P;
            if(D.SizeSquared()>3300.*3300.) continue;
            const double Along=FVector::DotProduct(D,Forward);
            if(Along< -530.) continue;
            const double Slow=Zone.bCrosswalk?315.:517.;
            MaxSpeed=FMath::Min(MaxSpeed,Slow+FMath::Max(0.,Along-930.)*.25);
            const int32 Owner=Priority[J].Road;
            if(Along>0. && Owner!=INDEX_NONE && Owner!=Path.Road)
                Room=FMath::Min(Room,Along-1210.);
        }
        MaxSpeed=FMath::Min(MaxSpeed,StoppingSpeed(Room));
        Car.bBrake=Car.Speed>MaxSpeed+25. || MaxSpeed<12.;
        Car.Speed+=FMath::Clamp(MaxSpeed-Car.Speed,-428.*Seconds,170.*Seconds);
        const double Move=FMath::Clamp(Car.Speed*Seconds,0.,FMath::Max(0.,Room));
        if(Move+.01<Car.Speed*Seconds) Car.Speed=0.;
        Car.Room=FMath::Max(0.,Car.Room-Move);
        Car.Arc=FMath::Fmod(Car.Arc+Move,Path.Run.Last());
        Car.Spin=FMath::Fmod(Car.Spin+Move/34.,2.*UE_DOUBLE_PI);
        Car.Pose=Path.Sample(Car.Arc);
    }
}

