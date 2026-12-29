#if __has_include("../Meridian/EBMMeridianCar.h") && __has_include("../MeridianTaxi/EBMSkyTaxi.h")
#include "EBMCityBus.h"
#include "../Meridian/EBMMeridianCar.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"

namespace EBMCoach
{
namespace Street
{
constexpr double Lane=164.;
constexpr double Cabin=151.;
constexpr double Cruise=1120.;
static FVector Left(const FVector& D) {return FVector(D.Y,-D.X,0.);}
static FVector Up(const FVector& P) {return P+FVector(0,0,Cabin);}
static bool Frame(const FTransform& T)
{
    return !T.ContainsNaN() && T.GetScale3D().Equals(FVector::OneVector,.001) &&
           T.GetUnitAxis(EAxis::Z).Z>.9999;
}
}

bool FRoute::Read(const FTransform& Owner,const TArray<FTransform>& Courts,
                  TSharedPtr<const TArray<FMeridianRoadNode>> Graph,const TArray<FSkyCabPort>& Stops)
{
    using namespace Street;
    if(!Frame(Owner) || Courts.Num()!=6 || Stops.Num()!=6 || !Graph || Graph->Num()<6 ||
       Graph->Num()>25000) return false;
    const TCHAR* Names[]={TEXT("works"),TEXT("market"),TEXT("clinic"),TEXT("exchange"),TEXT("harbour"),TEXT("crown")};
    Mouths.Init(INDEX_NONE,6);
    Stands.Reset();
    for(int32 I=0;I<Graph->Num();++I)
    {
        const auto& Node=(*Graph)[I];
        if(Node.Point.ContainsNaN() || FMath::Abs(Node.Point.Z-Owner.GetLocation().Z)>1.) return false;
        for(int32 J=0;J<6;++J)
        {
            const int32 K=Node.Next[J];
            if(K<INDEX_NONE || K>=Graph->Num()) return false;
            if(K!=I) continue;
            if(Mouths[J]!=INDEX_NONE) return false;
            Mouths[J]=I;
        }
    }
    for(int32 I=0;I<6;++I)
    {
        const int32 N=Mouths[I];
        const auto& Court=Courts[I];
        const auto& Stop=Stops[I];
        if(N==INDEX_NONE || !Frame(Court) || !Frame(Stop.Stand) || Stop.Key!=FName(Names[I])) return false;
        const auto Gate=Court.TransformPosition(FVector(-4600.,0.,0.));
        if(FVector::Dist((*Graph)[N].Point,Gate)>415.) return false;
        const auto Bay=Court.InverseTransformPosition(Stop.Stand.GetLocation());
        const double Sign=Bay.Y>0.?1.:-1.;
        if(!Bay.Equals(FVector(-2700.,Sign*1660.,Cabin),1.) ||
           FVector::DotProduct(Stop.Stand.GetUnitAxis(EAxis::X),Court.GetUnitAxis(EAxis::X))*Sign<.999)
            return false;
        Stands.Add(Stop.Stand);
    }
    City=Owner;
    Sites=Courts;
    Streets=MoveTemp(Graph);
    return true;
}

bool FRoute::Road(int32 From,int32 To,TArray<FVector>& Centre) const
{
    if(!Streets || !Mouths.IsValidIndex(From) || !Mouths.IsValidIndex(To) || From==To) return false;
    int32 Here=Mouths[From];
    TSet<int32> Visited;
    // Follow the service owner's exact downhill chain. Never splice a leg
    // between two close points on opposite sides of a building or canal.
    while(Streets->IsValidIndex(Here) && !Visited.Contains(Here))
    {
        Visited.Add(Here);
        const auto& Node=(*Streets)[Here];
        const int32 Next=Node.Next[To];
        if(Centre.IsEmpty() || FVector::Dist2D(Centre.Last(),Node.Point)>92. || Here==Mouths[To])
            Centre.Add(Street::Up(Node.Point));
        if(Here==Mouths[To]) return Next==Here && Centre.Num()>=5;
        if(!Streets->IsValidIndex(Next) || Next==Here ||
           FVector::Dist2D(Node.Point,(*Streets)[Next].Point)>803.) return false;
        Here=Next;
    }
    return false;
}

void FRoute::Push(const FVector& P,double Limit)
{
    const double Step=Path.IsEmpty()?0.:FVector::Dist(P,Path.Last().Point);
    if(!Path.IsEmpty() && Step<.25)
    {
        Path.Last().Limit=FMath::Min(Path.Last().Limit,Limit);
        return;
    }
    const double Accumulated=Length()+Step;
    Path.Add(FNode{P,Accumulated,Limit});
}

void FRoute::Curve(const FVector& A,const FVector& B,const FVector& C,const FVector& D,double Limit)
{
    const double Polygon=FVector::Dist(A,B)+FVector::Dist(B,C)+FVector::Dist(C,D);
    const int32 N=FMath::Clamp(FMath::CeilToInt(Polygon/54.),4,72);
    for(int32 K=0;K<=N;++K)
    {
        const double U=double(K)/N,V=1.-U;
        Push(A*(V*V*V)+B*(3.*U*V*V)+C*(3.*U*U*V)+D*(U*U*U),Limit);
    }
}

void FRoute::Apron(int32 Index,bool Out)
{
    using namespace Street;
    const auto& Stop=Stands[Index];
    const auto& Site=Sites[Index];
    const double Sign=Site.InverseTransformPosition(Stop.GetLocation()).Y>0.?1.:-1.;
    const bool Turn=(Sign>0.)==Out;
    const double Y=Out?Lane:-Lane;
    auto Local=[&](double X,double Side)
    {
        return Site.TransformPosition(FVector(X-4600.,Side,Cabin));
    };
    // Four-wheel steering fits the turn between the 16.6 m bay
    // and the fixed charge pillar at (22, ±9) in the entry frame.
    auto Circle=[&](int32 K)
    {
        const double Angle=UE_DOUBLE_PI*K/22.;
        return Local(1900.+226.*FMath::Sin(Angle),Sign*(1434.+226.*FMath::Cos(Angle)));
    };
    const double Start=Sign*(Turn?1208.:1660.);
    const FVector A=Local(1900.,Start),B=Local(945.,Start);
    const FVector C=Local(1210.,Y),D=Local(695.,Y);
    if(Out)
    {
        Push(Stop.GetLocation(),177.);
        if(Turn) for(int32 K=1;K<=22;++K) Push(Circle(K),177.);
        Curve(A,B,C,D,261.);
    }
    else
    {
        Curve(D,C,B,A,261.);
        if(Turn) for(int32 K=21;K>=0;--K) Push(Circle(K),177.);
        Push(Stop.GetLocation(),135.);
    }
}

bool FRoute::Plan(int32 From,int32 To)
{
    using namespace Street;
    Path.Reset();
    TArray<FVector> Raw;
    if(!Road(From,To,Raw)) return false;
    Departure=Stands[From];
    Arrival=Stands[To];
    int32 A=1,Z=Raw.Num()-2;
    while(A<Z && FVector::Dist2D(Raw[A],Raw[0])<632.) ++A;
    while(Z>A && FVector::Dist2D(Raw[Z],Raw.Last())<632.) --Z;
    if(Z-A<2) return false;
    const FVector First=(Raw[A+1]-Raw[A]).GetSafeNormal2D();
    const FVector Last=(Raw[Z]-Raw[Z-1]).GetSafeNormal2D();
    if(First.IsNearlyZero() || Last.IsNearlyZero()) return false;
    const FVector L=Raw[A]+Left(First)*Lane;
    const FVector R=Raw[Z]+Left(Last)*Lane;
    Apron(From,true);
    const FVector Gate=Path.Last().Point;
    Curve(Gate,Gate-Sites[From].GetUnitAxis(EAxis::X)*389.,L-First*419.,L,278.);

    // Place the inside of a turn on the intersection of its two left lane
    // tangents. Round that corner within the adjoining graph segments.
    for(int32 I=A+1;I<Z;++I)
    {
        const auto Incoming=Raw[I]-Raw[I-1],Outgoing=Raw[I+1]-Raw[I];
        const auto U=Incoming.GetSafeNormal2D(),V=Outgoing.GetSafeNormal2D();
        const double Dot=FVector::DotProduct(U,V);
        if(U.IsNearlyZero() || V.IsNearlyZero() || Dot<-.74) {Path.Reset();return false;}
        const auto Miter=((Left(U)+Left(V))*(Lane/(1.+Dot))).GetClampedToMaxSize(310.);
        const auto P=Raw[I]+Miter;
        if(Dot>.998){Push(P,Cruise);continue;}
        const double Trim=FMath::Min(348.,.42*FMath::Min(Incoming.Size2D(),Outgoing.Size2D()));
        const double Pace=Dot>.94?870.:Dot>.68?595.:328.;
        Curve(P-U*Trim,P-U*(Trim*.33),P+V*(Trim*.33),P+V*Trim,Pace);
    }
    const auto Finish=Sites[To].TransformPosition(FVector(-3905.,-Lane,Cabin));
    Curve(R,R+Last*419.,Finish-Sites[To].GetUnitAxis(EAxis::X)*389.,Finish,278.);
    Apron(To,false);
    if(Path.Num()<12 || Length()<3000. || Length()>900000.) {Path.Reset();return false;}
    Path.Last().Limit=0.;
    for(int32 I=Path.Num()-2;I>=0;--I)
    {
        const auto& Next=Path[I+1];
        auto& Here=Path[I];
        const double Gap=Next.Distance-Here.Distance;
        if(Gap<=0. || Gap>1400. || Here.Point.ContainsNaN()){Path.Reset();return false;}
        Here.Limit=FMath::Min(Here.Limit,FMath::Sqrt(Next.Limit*Next.Limit+2.*249.*Gap));
    }
    return true;
}

FTransform FRoute::At(double Distance,double& Limit) const
{
    if(Path.Num()<2){Limit=0.;return FTransform::Identity;}
    auto Locate=[&](double S,double* Cap)
    {
        int32 A=0,B=Path.Num()-1;
        while(B-A>1)
        {
            const int32 Mid=(A+B)/2;
            if(Path[Mid].Distance<=S) A=Mid; else B=Mid;
        }
        const auto& Prev=Path[A];
        const auto& Next=Path[B];
        const double Alpha=FMath::Clamp((S-Prev.Distance)/(Next.Distance-Prev.Distance),0.,1.);
        if(Cap) *Cap=FMath::Sqrt(FMath::Lerp(Prev.Limit*Prev.Limit,Next.Limit*Next.Limit,Alpha));
        return FMath::Lerp(Prev.Point,Next.Point,Alpha);
    };
    const FVector P=Locate(Distance,&Limit);
    const FVector D=Locate(Distance+77.,nullptr)-Locate(Distance-77.,nullptr);
    if(Distance<=0.) return Departure;
    if(Distance>=Length()) return Arrival;
    FQuat Heading=D.GetSafeNormal2D().Rotation().Quaternion();
    if(Distance<94.) Heading=FQuat::Slerp(Departure.GetRotation(),Heading,Distance/94.);
    if(Length()-Distance<94.) Heading=FQuat::Slerp(Arrival.GetRotation(),Heading,(Length()-Distance)/94.);
    return FTransform(Heading,P);
}
}
#endif

