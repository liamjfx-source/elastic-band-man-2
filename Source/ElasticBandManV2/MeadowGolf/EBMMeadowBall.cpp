#include "EBMMeadowRound.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace EBMMeadow
{
namespace Course
{
static FCollisionQueryParams Query(const FRound& R,int32 I)
{
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMMeadow),false,R.Owner.Get());
    if(R.Hero.IsValid())Q.AddIgnoredActor(R.Hero.Get());
    if(R.Courses[I].Flag.IsValid())Q.AddIgnoredActor(R.Courses[I].Flag.Get());
    return Q;
}
static bool Floor(const FHitResult& Hit)
{
    auto* C=Hit.GetComponent();
    return Hit.IsValidBlockingHit() && IsValid(C) && C->GetMobility()==EComponentMobility::Static &&
        !C->IsSimulatingPhysics() && Hit.ImpactNormal.Z>.78;
}
constexpr double Roll=186.;
}

bool FLane::Ready() const
{
    if(!TeeRef.IsValid() || !CupRef.IsValid() || (bHasFlag && !Flag.IsValid()) ||
       FVector::Dist2D(Tee,TeeRef->GetActorLocation())>4. ||
       FVector::Dist2D(Hole,CupRef->GetActorLocation())>4.)return false;
    for(const auto& A:Sand)if(!A.IsValid())return false;
    return true;
}
bool FLane::InSand(const FVector& Here) const
{
    for(const auto& A:Sand)
    {
        if(!A.IsValid())continue;
        const FBox Box=A->GetComponentsBoundingBox(true);
        if(Box.IsValid && Box.ExpandBy(FVector(0.,0.,42.)).IsInsideOrOn(Here))return true;
    }
    return false;
}

bool FRound::Ground(int32 I,const FVector& P,FHitResult& Hit,double Up,double Down) const
{
    if(!Owner.IsValid() || I<0 || I>=3 || P.ContainsNaN())return false;
    return Owner->GetWorld()->LineTraceSingleByChannel(Hit,P+FVector::UpVector*Up,
        P-FVector::UpVector*Down,ECC_Pawn,Course::Query(*this,I)) && Course::Floor(Hit);
}

bool FRound::Bind(AEBMMeadowGolf& A,const TArray<FEBMMeadowLane>& Holes)
{
    if(Holes.Num()!=3 || !A.GetWorld())return false;
    Owner=&A;
    TSet<const AActor*> Seen;
    for(int32 I=0;I<3;++I)
    {
        const auto& Row=Holes[I];
        auto& Lane=Courses[I];
        auto Good=[&A](AActor* Marker)
        {
            return IsValid(Marker) && Marker!=&A && Marker->GetWorld()==A.GetWorld();
        };
        for(AActor* Marker:{Row.Tee.Get(),Row.Cup.Get()})
        {
            if(!Good(Marker) || Seen.Contains(Marker))return false;
            Seen.Add(Marker);
        }
        Lane.TeeRef=Row.Tee.Get();
        Lane.CupRef=Row.Cup.Get();
        if(Row.Pin)
        {
            if(!Good(Row.Pin.Get()) || FVector::Dist2D(Row.Pin->GetActorLocation(),Row.Cup->GetActorLocation())>70.)return false;
            const auto Extent=Row.Pin->GetComponentsBoundingBox(true).GetExtent();
            if(Extent.X>200. || Extent.Y>200.)return false;
            Lane.Flag=Row.Pin.Get();
            Lane.bHasFlag=true;
        }
        for(const auto& Patch:Row.Sand)
        {
            if(!Good(Patch.Get()) || Patch==Row.Pin)return false;
            const FBox Box=Patch->GetComponentsBoundingBox(true);
            if(!Box.IsValid || Box.GetExtent().GetMax()>1800.)return false;
            Lane.Sand.Add(Patch.Get());
        }
        FHitResult Tee,Cup;
        if(!Ground(I,Row.Tee->GetActorLocation(),Tee,36.,220.) ||
           !Ground(I,Row.Cup->GetActorLocation(),Cup,36.,220.) ||
           Tee.ImpactNormal.Z<.955 || Cup.ImpactNormal.Z<.965)return false;
        Lane.Tee=Tee.ImpactPoint+FVector::UpVector*(Radius+1.);
        Lane.Hole=Cup.ImpactPoint+FVector::UpVector*(Radius+1.);
        const double D=FVector::Dist2D(Lane.Tee,Lane.Hole);
        if(D<2700. || D>12000. || FMath::Abs(Lane.Tee.Z-Lane.Hole.Z)>.13*D ||
           Lane.InSand(Lane.Tee) || Lane.InSand(Lane.Hole))return false;
        for(int32 J=0;J<I;++J)
            if(FVector::Dist2D(Lane.Tee,Courses[J].Tee)<350. ||
               FVector::Dist2D(Lane.Hole,Courses[J].Hole)<350.)return false;
    }
    return true;
}

bool FRound::InPlay(const FVector& P) const
{
    if(Index<0 || Index>2 || P.ContainsNaN() || !Courses[Index].Ready())return false;
    const auto& L=Courses[Index];
    const FVector D=L.Hole-L.Tee;
    const FVector XY(D.X,D.Y,0.);
    const double T=FMath::Clamp(FVector::DotProduct(P-L.Tee,XY)/XY.SizeSquared(),0.,1.);
    const FVector Line=L.Tee+D*T;
    return FVector::Dist2D(Line,P)<=2300. && P.Z>Line.Z-940. && P.Z<Line.Z+6200.;
}

double FRound::Metres() const
{
    return FVector::Dist2D(Ball,Courses[Index].Hole)/100.;
}
bool FRound::Putting() const
{
    return Metres()<=12. && !Courses[Index].InSand(Ball);
}

void FRound::Strike(AEBMCharacter& H)
{
    const double G=-H.GetWorld()->GetGravityZ();
    if(G<400. || G>2000. || !FMath::IsFinite(G) || !Address(H)){Cancel();return;}
    const auto& L=Courses[Index];
    const double D=FMath::Max(15.,Metres()*100.);
    const double Rise=L.Hole.Z-Ball.Z;
    const bool Sand=L.InSand(Ball);
    const double Power=Easy?1.:FMath::Clamp(.57+.86*Level,.57,1.43);
    if(Putting())
    {
        // A gentle roll along the actual surface. Aim slightly through the cup.
        const double Work=FMath::Max(4400.,2.*(D*Course::Roll*1.075+Rise*G*.67));
        Velocity=Forward*FMath::Sqrt(Work*Power);
        Stage=EPlay::Rolling;
    }
    else
    {
        const double Loft=FMath::DegreesToRadians(Sand?56.:D>3300.?43.:48.);
        const double Range=FMath::Clamp(D*(Sand?.54:D>3300.?.72:.79)*Power,45.,9200.);
        const double Run=FMath::Max(Range*.45,Range*FMath::Tan(Loft)-Rise*(Range/D));
        const double Horizontal=Range*FMath::Sqrt(G/(2.*Run));
        Velocity=Forward*Horizontal+FVector::UpVector*Horizontal*FMath::Tan(Loft);
        Stage=EPlay::Flight;
    }
    Lie=Ball;
    ++Shots;
    Carry=Elapsed=Slow=TrailAt=0.;
    NextDot=0;
    Path.Reset();
    StruckAt=H.GetWorld()->GetTimeSeconds();
    Aim=0;
    H.Notify(FString::Printf(TEXT("Hole %d    Shot %d    %s"),Index+1,Shots,
        Stage==EPlay::Rolling?TEXT("Putt"):Sand?TEXT("Sand wedge"):TEXT("Pitch")));
}

void FRound::Drop(AEBMCharacter& H,const TCHAR* Message)
{
    Ball=Lie;
    Velocity=FVector::ZeroVector;
    Stage=EPlay::Rest;
    Path.Reset();
    H.Notify(Message);
}

bool FRound::Sink(const FVector& A,const FVector& B)
{
    if(Stage!=EPlay::Rolling || Velocity.Size()>310.)return false;
    const FVector Cup=Courses[Index].Hole;
    const FVector Near=FMath::ClosestPointOnSegment(Cup,A,B);
    if(FVector::Dist2D(Near,Cup)>Mouth || FMath::Abs(Near.Z-Cup.Z)>12.)return false;
    Ball=Cup-FVector::UpVector*3.;
    Velocity=FVector::ZeroVector;
    Stage=EPlay::Holed;
    Path.Reset();
    return true;
}
void FRound::Simulate(AEBMCharacter& H,double Dt)
{
    auto& W=*H.GetWorld();
    const FVector Down(0.,0.,W.GetGravityZ());
    if(Dt>.45 || !FMath::IsFinite(Dt) || Down.ContainsNaN() || Down.Z> -400. || Down.Z< -2000.)
    {
        Drop(H,TEXT("Let's take that shot again from the last spot."));
        return;
    }
    Carry+=FMath::Max(0.,Dt);
    const auto Sphere=FCollisionShape::MakeSphere(float(Radius));
    const auto Q=Course::Query(*this,Index);
    while(Carry>=Rate && (Stage==EPlay::Flight || Stage==EPlay::Rolling))
    {
        Carry-=Rate;
        Elapsed+=Rate;
        if(!InPlay(Ball) || Velocity.ContainsNaN() || Elapsed>16.)
        {
            Drop(H,TEXT("Out of play. Your ball is back at the last spot."));
            return;
        }
        const auto& L=Courses[Index];
        const FVector From=Ball;
        if(Stage==EPlay::Flight)
        {
            const FVector To=Ball+(Velocity+Down*(Rate*.5))*Rate;
            FHitResult Hit;
            if(W.SweepSingleByChannel(Hit,Ball,To,FQuat::Identity,ECC_Pawn,Sphere,Q))
            {
                if(!Hit.IsValidBlockingHit() || !Course::Floor(Hit))
                {
                    Drop(H,TEXT("A blocked shot. Try turning your aim in the book."));
                    return;
                }
                const FVector Normal=Hit.ImpactNormal.GetSafeNormal();
                Ball=Hit.Location+Normal*.5;
                Velocity+=Down*(Rate*Hit.Time);
                const bool Sand=L.InSand(Ball);
                const double Bounce=FMath::Max(0.,-FVector::DotProduct(Velocity,Normal))*(Sand?.05:.23);
                Velocity=FVector::VectorPlaneProject(Velocity,Normal)*(Sand?.19:.61);
                if(Bounce>98.)Velocity+=Normal*Bounce;
                else Stage=EPlay::Rolling;
            }
            else
            {
                Ball=To;
                Velocity+=Down*Rate;
            }
        }
        else
        {
            FHitResult GroundHit;
            if(!Ground(Index,Ball,GroundHit,17.,28.))
            {
                Stage=EPlay::Flight;
                continue;
            }
            const FVector Normal=GroundHit.ImpactNormal;
            const double Decel=L.InSand(Ball)?720.:Course::Roll;
            Velocity=FVector::VectorPlaneProject(Velocity+Down*Rate,Normal);
            Velocity=Velocity.GetSafeNormal()*FMath::Max(0.,Velocity.Size()-Decel*Rate);
            const FVector Next=Ball+Velocity*Rate;
            FHitResult Foot;
            if(!Ground(Index,Next,Foot,18.,33.) || Ball.Z-Foot.ImpactPoint.Z>Radius+9.)
            {
                Stage=EPlay::Flight;
                continue;
            }
            const FVector To=Foot.ImpactPoint+FVector::UpVector*((Radius+.75)/Foot.ImpactNormal.Z);
            FHitResult Block;
            if(FMath::Abs(To.Z-Ball.Z)>9. ||
               W.SweepSingleByChannel(Block,Ball,To,FQuat::Identity,ECC_Pawn,Sphere,Q))
            {
                if(Block.bStartPenetrating || FMath::Abs(To.Z-Ball.Z)>9.)
                {
                    Drop(H,TEXT("Your ball rolled off the path. Try again from the last spot."));
                    return;
                }
                Velocity=FVector::ZeroVector;
            }
            else Ball=To;
            if(Sink(From,Ball))break;
            Slow=Velocity.SizeSquared()<121.?Slow+Rate:0.;
            if(Slow>.22)
            {
                if(!InPlay(Ball))
                {
                    Drop(H,TEXT("Outside the course. Pick up from the last spot."));
                    return;
                }
                Velocity=FVector::ZeroVector;
                Stage=EPlay::Rest;
                Path.Reset();
                H.Notify(FString::Printf(TEXT("%.1f m to the flag. Walk over to your ball."),Metres()));
                break;
            }
        }
        if(Elapsed>=TrailAt)
        {
            if(Path.Num()<Dots)Path.Add(Ball);
            else Path[NextDot]=Ball;
            NextDot=(NextDot+1)%Dots;
            TrailAt=Elapsed+.046;
        }
    }
}
}
