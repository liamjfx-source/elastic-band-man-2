#if __has_include("../CombatKit/EBMCombatKit.h") && __has_include("../Journey/EBMJourney.h")
#include "EBMLoopMotion.h"
#include "../EBMWorld.h"
#include "../Journey/EBMJourney.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMLoopFlight
{
using EStyle=EBMKit::ELauncher;

namespace Motion
{
static double Ease(double T)
{
    T=FMath::Clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}

static bool Free(AEBMCharacter& H)
{
    const auto* M=H.GetCharacterMovement();
    return M && M->IsMovingOnGround() && !H.bIsCrouched && !M->bWantsToCrouch &&
        H.Bands>0 && !H.IsHidden() && H.IsActorTickEnabled() && H.GetActorEnableCollision() &&
        !H.bGrappling && !H.bCharging && !H.Swing.Active() && !H.IsPlayingRootMotion() &&
        !H.GetAttachParentActor() && H.IsLocallyControlled() &&
        H.HasAuthority() && H.GetNetMode()==NM_Standalone && AEBMController::CanFreeSwing(H);
}

static bool Same(AActor* A,AEBMNode* N)
{
    return IsValid(A) && IsValid(N) && (A==N || A->GetOwner()==N || A->GetAttachParentActor()==N);
}
}

const TCHAR* FShot::Model() const
{
    switch(Style)
    {
        case EStyle::Standard:return bSpecial?TEXT("Aurora"):TEXT("Sun");
        case EStyle::Kite:return TEXT("Kite");
        case EStyle::Hammer:return TEXT("Hammer");
        case EStyle::Shuttle:return TEXT("Shuttle");
        default:return nullptr;
    }
}

bool FShot::Begin(AEBMCharacter& H,const EBMCombat::Strike& Outcome,EStyle Kind)
{
    auto* W=H.GetWorld();
    auto* N=H.Target.Get();
    if(!W || !IsValid(N) || W!=N->GetWorld() || N->Kind!=EEBMKind::Enemy || N->HP<=0 ||
       N->bDepleted || Outcome.damage<0 || Outcome.damage>N->HP || !Motion::Free(H) ||
       !H.GetCapsuleComponent() || !H.GetMesh() || H.GetMesh()->GetNumBones()!=47) return false;
    const auto& Cue=H.BandShot;
    Start=Cue.At;
    Origin=Cue.Origin;
    Mark=Cue.Destination;
    const double Gap=H.NextCombatAt-Start;
    if(!FMath::IsFinite(Start) || Start<0. || !FMath::IsFinite(Gap) || Gap<.25 ||
       Origin.ContainsNaN() || Mark.ContainsNaN() || !Mark.Equals(N->GetActorLocation(),3.) ||
       !Origin.Equals(H.GetActorLocation(),3.) || !FMath::IsNearlyEqual(double(W->GetTimeSeconds()),Start,.01))
        return false;
    if(const auto* Run=UEBMJourney::Find(H))
    {
        if(!Run->Writable()) return false;
        Session=Run->Ticket().Session;
        bSession=true;
    }
    Body=H.GetMesh();
    Target=N;
    for(const FName Bone:{FName(TEXT("hand_l")),FName(TEXT("hand_r")),
                          FName(TEXT("middle_01_l")),FName(TEXT("middle_01_r"))})
        if(Body->GetBoneIndex(Bone)==INDEX_NONE) return false;

    Style=Kind;
    bHit=Outcome.damage>0;
    bCritical=bHit && Outcome.critical;
    bSpecial=Cue.Special;
    bSimple=FParse::Param(FCommandLine::Get(),TEXT("EBMSimpleLoops"));
#if PLATFORM_ANDROID || PLATFORM_IOS
    bSimple=true;
#endif
    // #113 winds until .22, snaps through .41 and starts recoil at .47.
    // A high-level Shuttle may cut the available display time. It must
    // never gate a new shot or schedule a second callback.
    Duration=bSpecial?.53:.44;
    Finish=FMath::Min(Duration*.985,Gap*.98);
    Snap=FMath::Min(Duration*.405,Finish*.615);
    Arrive=FMath::Min(Duration*(Style==EStyle::Shuttle?.62:.695),Finish*.823);
    const FVector Chest=Origin+FVector::UpVector*H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.4;
    Aim=(Mark-Chest).GetSafeNormal();
    Right=FVector::CrossProduct(FVector::UpVector,Aim).GetSafeNormal();
    if(Right.IsNearlyZero()) Right=H.GetActorRightVector().GetSafeNormal2D();
    Up=FVector::CrossProduct(Aim,Right).GetSafeNormal();
    if(Aim.IsNearlyZero() || Up.IsNearlyZero() || !Model()) return false;
    Right=FVector::CrossProduct(Up,Aim).GetSafeNormal();

    // Keep an accepted world-space contact even when the following host
    // lines hide a defeated node. This query only shortens the drawing.
    End=Mark;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMLoopFace),false,&H);
    FHitResult Surface;
    if(W->LineTraceSingleByChannel(Surface,Origin,Mark,ECC_Visibility,Q) &&
       Motion::Same(Surface.GetActor(),N))
        End=Surface.ImpactPoint;
    if(bHit) End-=Aim*4.;
    else
    {
        const double Width=FMath::Clamp(double(N->GetSimpleCollisionRadius())+41.,76.,161.);
        End=End+Right*Width+Up*33.-Aim*23.;
    }
    return !End.ContainsNaN() && FVector::DistSquared(Origin,End)<14500.*14500.;
}

bool FShot::Palms(AEBMCharacter& H,double Age,FRing& R) const
{
    auto* Mesh=Body.Get();
    if(!Mesh) return false;
    const auto Palm=[Mesh](FName Hand,FName Finger)
    {
        return FMath::Lerp(Mesh->GetSocketLocation(Hand),Mesh->GetSocketLocation(Finger),.73);
    };
    const auto A=Palm(TEXT("hand_l"),TEXT("middle_01_l"));
    const auto B=Palm(TEXT("hand_r"),TEXT("middle_01_r"));
    if(A.ContainsNaN() || B.ContainsNaN() || FVector::DistSquared(A,Origin)>495.*495. ||
       FVector::DistSquared(B,Origin)>495.*495.) return false;
    // Start folded around the throwing hand. Don't cut through the head
    // when the heavy wind-up puts the two wrists behind the shoulders.
    const FVector Torso=H.GetActorLocation()+FVector::UpVector*
        H.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.4;
    const double Clear=FMath::PointDistToSegment(Torso,A,B);
    const double Join=Motion::Ease((Age/Snap-(bSpecial?.72:.46))/(bSpecial?.25:.45))*
                      Motion::Ease((Clear-28.)/19.);
    const FVector Left=FMath::Lerp(B-Right*23.,A,Join);
    FVector Across=(B-Left).GetSafeNormal();
    if(Across.IsNearlyZero()) Across=Right;
    FVector Top=FVector::VectorPlaneProject(Up,Across).GetSafeNormal();
    if(Top.IsNearlyZero()) Top=FVector::VectorPlaneProject(Aim,Across).GetSafeNormal();
    if(Top.IsNearlyZero()) return false;
    R.Wide=FMath::Clamp(FVector::Dist(Left,B)*.5,8.,185.);
    R.Centre=B-Across*R.Wide;
    if(Join>.1)
    {
        FHitResult Block;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMLoopHands),false,&H);
        if(H.GetWorld()->LineTraceSingleByChannel(Block,B,Left,ECC_Visibility,Q) &&
           !Motion::Same(Block.GetActor(),Target.Get())) return false;
    }
    R.Tall=FMath::Clamp((bSpecial?325.:222.)/R.Wide,4.,bSpecial?18.:13.);
    R.Turn=FRotationMatrix::MakeFromXY(Across,Top).ToQuat();
    R.Thickness=FMath::Clamp(FMath::Sqrt(21./R.Wide),.46,1.18)*(bSpecial?1.35:1.);
    R.bShow=Age>.018;
    return !R.Centre.ContainsNaN();
}

bool FShot::Path(AEBMCharacter& H,double Age,FRing& R)
{
    const double T=FMath::Clamp((Age-Snap)/(Arrive-Snap),0.,1.);
    const bool Kite=Style==EStyle::Kite,Heavy=Style==EStyle::Hammer,Fast=Style==EStyle::Shuttle;
    const double U=Fast?T*(2.-T):T;
    const double Sweep=4.*U*(1.-U);
    const double Stretch=Motion::Ease(U/.59);
    const double Far=FMath::Clamp(FVector::Dist(Drawn.Centre,End)/530.,.05,1.);
    const double Width=Heavy?24.:Fast?10.:15.;
    const double Lift=Heavy?39.:Kite?23.:Fast?4.:13.;
    R.Centre=FMath::Lerp(Drawn.Centre,End,U)+
        (Up*Lift+Right*(Kite?-24.:bHit?0.:42.))*Sweep*Far;
    if(R.Centre.ContainsNaN()) return false;
    // A closed door or a moving body may now obstruct this purely visual
    // path. Hide immediately instead of retargeting or hitting it.
    FHitResult Obstacle;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMLoopTravel),false,&H);
    if(H.GetWorld()->LineTraceSingleByChannel(Obstacle,Last,R.Centre,ECC_Visibility,Q))
    {
        if(!bHit || !Motion::Same(Obstacle.GetActor(),Target.Get()) ||
           FVector::DistSquared(Obstacle.ImpactPoint,End)>95.*95.) return false;
        End=Obstacle.ImpactPoint-Aim*3.;
        R.Centre=End;
        Arrive=Age;
    }
    Last=R.Centre;
    const auto Plane=FRotationMatrix::MakeFromXY(Right,Up).ToQuat();
    R.Turn=FQuat::Slerp(Drawn.Turn,Plane,Stretch).GetNormalized();
    R.Wide=FMath::Lerp(Drawn.Wide,Width*(bSpecial?1.47:1.),Stretch);
    R.Tall=FMath::Lerp(Drawn.Tall,(Fast?23.:Kite?19.:Heavy?18.:14.)*(bSpecial?1.45:1.),Stretch);
    R.Thickness=FMath::Lerp(Drawn.Thickness,(Heavy?1.55:.98)*(bSpecial?1.43:1.),Stretch);
    R.Spin=U*(Fast?8.4:Kite?2.25:Heavy?.93:4.9);
    R.Round=FMath::Lerp(Drawn.Round,Kite?.64:Heavy?2.11:1.65685424949,Stretch);
    R.bShow=true;
    return true;
}

void FShot::FinishAt(double Age,FDisplay& Out) const
{
    const double T=FMath::Clamp((Age-Arrive)/FMath::Max(.001,Finish-Arrive),0.,1.);
    const double Grow=T*(2.-T);
    auto& R=Out.Main;
    R.Turn=FRotationMatrix::MakeFromXY(Right,Up).ToQuat();
    if(!bHit)
    {
        // Empty loops fold sideways and tumble away. No sparkle on a miss.
        R.Centre=End+Right*(Grow*17.)-Up*(17.*T*T);
        R.Wide=15.-11.*Grow;
        R.Tall=11.-9.*Grow;
        R.Thickness=FMath::Max(.08,1.-T);
        R.Spin=4.9+4.*T;
        R.bShow=T<.965;
        return;
    }
    R.Centre=End-Aim*Grow*7.;
    R.Wide=(bSpecial?22.:15.)+(bCritical?57.:bSpecial?46.:27.)*Grow;
    R.Tall=R.Wide*(bCritical?1.:.85);
    R.Round=bCritical?.52:Style==EStyle::Kite?.81:1.65685424949;
    R.Spin=(bCritical?.78:bSpecial?.3:.05)+Grow*(bCritical?1.37:.32);
    R.Thickness=(bSpecial?2.1:1.45)*FMath::Max(.06,1.-T*T);
    R.bShow=T<.972;
    if(!bSimple && (bSpecial || bCritical) && T>.09)
    {
        Out.Echo=R;
        auto& E=Out.Echo;
        E.Centre-=Aim*2.;
        E.Wide*=.68;
        E.Tall*=.68;
        E.Spin+=.785;
        E.Round=bCritical?.52:1.15;
        E.Thickness*=.61*Motion::Ease((T-.09)/.16);
        E.bShow=E.Thickness>.09;
    }
}

bool FShot::Frame(AEBMCharacter& H,FDisplay& Out)
{
    auto* W=H.GetWorld();
    const auto& Cue=H.BandShot;
    if(!W || !Body.IsValid() || Body.Get()!=H.GetMesh() || !Body->IsVisible() ||
       Cue.At!=Start || Cue.Special!=bSpecial || !Cue.Destination.Equals(Mark,.02) ||
       !Motion::Free(H) || !H.GetCapsuleComponent() || H.GetActorLocation().ContainsNaN() ||
       FVector::DistSquared(H.GetActorLocation(),Origin)>320.*320.) return false;
    const auto* Run=UEBMJourney::Find(H);
    if(bSession?(!Run || !Run->Writable() || Run->Ticket().Session!=Session):Run!=nullptr) return false;
    const double Age=W->GetTimeSeconds()-Start;
    if(!FMath::IsFinite(Age) || Age<0. || Age>=Finish) return false;
    if(Age<Snap) return Palms(H,Age,Out.Main);
    if(!bReleased)
    {
        if(!Palms(H,Snap,Drawn)) return false;
        Last=Drawn.Centre;
        bReleased=true;
    }
    if(Age<Arrive) return Path(H,Age,Out.Main);
    // Sweep the final section even when an entire flight fits in a hitch.
    if(!Last.Equals(End,.1))
    {
        FRing Terminal;
        if(!Path(H,Arrive,Terminal)) return false;
    }
    FinishAt(Age,Out);
    return true;
}
}
#endif

