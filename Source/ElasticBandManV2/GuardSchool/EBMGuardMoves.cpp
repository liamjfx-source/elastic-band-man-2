#include "EBMGuardMoves.h"
#include "../EBMWorld.h"
#include "../Journey/EBMJourney.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMGuardSchool
{
bool Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMGuardSchool")) &&
        FParse::Param(FCommandLine::Get(),TEXT("EBMCheckpointPatrol"));
    return On;
}

bool FMove::Same(const AEBMCharacter& H) const
{
    if(!Running) return true;
    const auto* Run=UEBMJourney::Find(H);
    return Lesson.IsValid()?Run && Run->Writable() && Run->Ticket().Session==Lesson:!Run;
}

void FMove::Lock(AEBMCharacter& H,AEBMNode& N,ERole Role,const FHitResult& Floor,
                 double Radius,FTransform& Circle)
{
    *this=FMove{};
    if(!Enabled() || H.GetNetMode()!=NM_Standalone || N.ActorHasTag(TEXT("EBM_CALDERWICK_COMBAT")) ||
       N.ActorHasTag(TEXT("EBM_FIELD_FREIGHT_BOSS")) || !H.GetCapsuleComponent()) return;
    const auto* Run=UEBMJourney::Find(H);
    if(Run && !Run->Writable()) return;
    if(Run) Lesson=Run->Ticket().Session;
    Running=true;
    if(Role==ERole::Patrol) return;
    const auto Origin=Floor.ImpactPoint;
    const auto Normal=Floor.ImpactNormal;
    const auto Forward=FVector::VectorPlaneProject(Origin-N.GetActorLocation(),Normal).GetSafeNormal();
    if(Normal.Z<.975 || Forward.IsNearlyZero() || Forward.ContainsNaN()) return;
    const FQuat Basis=FRotationMatrix::MakeFromZX(Normal,Forward).ToQuat();
    const bool Runner=Role==ERole::Runner;
    const double X=Runner?131.:55.;
    const double Y=Runner?42.:156.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMGuardLane),false,&N);
    Q.AddIgnoredActor(&H);
    // A step, wall or missing part of the floor keeps the original circle.
    // A warning never slides or turns to follow a player after locking.
    const auto Axis=FVector::UpVector;
    for(int32 I=0;I<12;++I)
    {
        const double A=2.*UE_DOUBLE_PI*I/12.;
        const FVector P=Origin+Basis.RotateVector(FVector(X*FMath::Cos(A),Y*FMath::Sin(A),0.));
        FHitResult V;
        if(!H.GetWorld()->LineTraceSingleByProfile(V,P+Axis*52.,P-Axis*20.,TEXT("Pawn"),Q) ||
           !V.IsValidBlockingHit() || !V.ImpactPoint.Equals(P,3.) ||
           FVector::DotProduct(V.ImpactNormal,Normal)<.974 ||
           H.GetWorld()->LineTraceTestByChannel(Origin+Axis*18.,P+Axis*18.,ECC_Visibility,Q)) return;
    }
    Narrow=Runner;
    Broad=!Runner;
    Scale=FVector(X/Radius,Y/Radius,1.);
    Circle.SetRotation(Basis);
    Circle.SetScale3D(Scale);
}

bool FMove::Miss(const AEBMCharacter& H,const FTransform& Circle,double Radius) const
{
    auto* C=H.GetCapsuleComponent();
    if(!C) return true;
    const FVector Feet=H.GetActorLocation()-FVector::UpVector*C->GetScaledCapsuleHalfHeight();
    const auto Local=Circle.InverseTransformPosition(Feet);
    return Local.ContainsNaN() || FMath::Abs(Local.Z+3.)>48. ||
        Local.SizeSquared2D()>Radius*Radius;
}

double FMove::Delay(double Standard) const
{
    return Narrow?1.04:Broad?1.34:Standard;
}

double FMove::Flinch(double Now) const
{
    if(!Running || Wait<=Now) return 0.;
    const double T=FMath::Clamp((Wait-Now)/.92,0.,1.);
    return FMath::Sin(UE_DOUBLE_PI*T)*(.55+.45*T);
}

FVector FMove::Swing(const FVector& Spot,double Side,double Wind,bool Left) const
{
    if(Narrow) return Spot+FVector(22.,Side*4.,-15.);
    // Move the two mitts in the same direction across the short axis
    // of the attacker's body. At contact the pads straddle the centre.
    const double Arc=FMath::SmoothStep(.72,1.,Wind);
    const double Sweep=(Left?1.:-1.)*(1.-Arc);
    return Spot+FVector(-7.,Side*25.+Sweep*97.,-24.+14.*FMath::Abs(Sweep));
}
}

