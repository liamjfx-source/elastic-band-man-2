#include "EBMSolaGuard.h"
#include "../EBMWorld.h"
#include "../Journey/EBMJourney.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Math/RotationMatrix.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMSola
{
constexpr double Recharge=12.;
constexpr double Reach=440.;
constexpr const TCHAR* TrailPage=TEXT("companions");

bool Enabled()
{
    static const bool bRequested=FParse::Param(FCommandLine::Get(),TEXT("EBMSolaGuard"));
    return bRequested;
}

bool Trained(const UEBMJourney& Run)
{
    // Guide->PointsAt and an accepted Gather already own the Stone bit.
    return Run.Get(TrailPage,TEXT("with"))==3 && (Run.Get(TrailPage,TEXT("home"))&4)!=0 &&
           Run.Get(TrailPage,TEXT("invite"))>0 && (Run.Get(TrailPage,TEXT("seen"))&4)!=0;
}

double FGuard::Remaining(const UEBMJourney& Run,double Now) const
{
    if(!Ticket.IsValid() || Ticket!=Run.Ticket().Session) return 0.;
    return FMath::Clamp(Last+Recharge-Now,0.,Recharge);
}

FString FGuard::Describe(const UEBMJourney& Run,double Now) const
{
    if(!Trained(Run)) return TEXT("Gather stone where Sola points. She will learn to soften enemy hits.");
    const double Time=Remaining(Run,Now);
    if(Time>0.) return FString::Printf(TEXT("Sola is recharging. Ready in %d s. Stay close together."),FMath::CeilToInt(Time));
    return TEXT("Stay close to Sola. She can soften one hit every 12 seconds.");
}

void FGuard::Catch(AEBMCharacter& Hero,AEBMNode& Enemy,const UEBMJourney& Run,
                   AActor& Drone,UStaticMeshComponent& Body,int32& Incoming)
{
    // Contact has already passed the native release, dodge and kit gates.
    // Never consume a pulse on a miss or turn the last point into immunity.
    if(!Enabled() || Incoming<=1 || !Hero.HasAuthority() || !Enemy.HasAuthority() ||
       Hero.GetNetMode()!=NM_Standalone || !Run.Writable() || !Run.Ticket().Session.IsValid() ||
       !Trained(Run) || Hero.Bands<=0 || Hero.IsHidden() || !Hero.GetActorEnableCollision() ||
       Hero.GetAttachParentActor() || !Hero.Aggro.Contains(&Enemy) || Enemy.bDepleted ||
       Enemy.HP<=0 || Enemy.Kind!=EEBMKind::Enemy || Enemy.IsHidden() ||
       Drone.IsHidden() || Drone.GetOwner()!=&Hero || Body.GetOwner()!=&Drone ||
       !Body.IsRegistered() || !Body.IsVisible() || !Body.GetStaticMesh()) return;
    UWorld* W=Hero.GetWorld();
    if(!W || W!=Enemy.GetWorld() || W!=Drone.GetWorld()) return;
    const double Now=W->GetTimeSeconds();
    if(!FMath::IsFinite(Now) || Remaining(Run,Now)>0.) return;
    const FVector From=Body.GetComponentLocation();
    const FVector To=Hero.GetActorLocation();
    const FVector Hit=Enemy.GetActorLocation();
    if(From.ContainsNaN() || To.ContainsNaN() || Hit.ContainsNaN() ||
       FVector::DistSquared(From,To)>Reach*Reach || FVector::DistSquared(Hit,To)>250.*250.) return;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSolaView),false,&Hero);
    Q.AddIgnoredActor(&Drone);
    if(W->LineTraceTestByChannel(From,To,ECC_Visibility,Q)) return;
    const int32 Saved=FMath::Min(Incoming-1,FMath::Clamp(Incoming/3,1,4));
    Ticket=Run.Ticket().Session;
    Last=Now;
    Origin=From;
    Out=(Hit-To).GetSafeNormal2D();
    if(Out.IsNearlyZero()) Out=Hero.GetActorForwardVector().GetSafeNormal2D();
    Centre=To;
    bDraw=true;
    Incoming-=Saved;
    Hero.Notify(FString::Printf(TEXT("Sola caught %d band%s for you!"),Saved,Saved==1?TEXT(""):TEXT("s")));
}

void FGuard::Move(UStaticMeshComponent* Fan,int32 Number,AEBMCharacter& Hero,double Now) const
{
    if(!Fan || Number<0 || Number>2) return;
    // The three little suns fan out in a tilted arc facing the attacker.
    // Freeze the hit centre so a new target cannot redirect a spent pulse.
    const double T=(Now-Last-.045*Number)/.58;
    if(!bDraw || T<0. || T>=1. || Hero.Bands<=0 ||
       FVector::DistSquared(Hero.GetActorLocation(),Centre)>155.*155.)
    {
        if(Fan->IsVisible()) Fan->SetVisibility(false);
        return;
    }
    const FVector Side=FVector::CrossProduct(FVector::UpVector,Out);
    const double S=Number-1.;
    const double ReachT=FMath::Min(1.,T*2.3);
    const double Step=ReachT*ReachT*(3.-2.*ReachT);
    const FVector Goal=Centre+Out*(51.-7.*FMath::Abs(S))+Side*(22.*S)+FVector(0,0,34.-20.*FMath::Abs(S));
    const FVector At=FMath::Lerp(Origin,Goal,Step)+FVector(0,0,21.*FMath::Sin(Step*UE_DOUBLE_PI)+22.*T*T);
    const double Size=.15+1.73*FMath::Sin(T*UE_DOUBLE_PI);
    const FVector Normal=(Out+.29*S*Side+.16*FVector::UpVector).GetSafeNormal();
    const FQuat Twist=FQuat(Normal,7.2*T+S*.68)*FRotationMatrix::MakeFromZ(Normal).ToQuat();
    Fan->SetWorldTransform(FTransform(Twist,At,FVector(Size)));
    if(!Fan->IsVisible()) Fan->SetVisibility(true);
}
}

