#if __has_include("../SkiMotion/CoilSkiSignals.h") && __has_include("../EBMCoilAnim.h") && __has_include("../EBMSkiEquipment.h")
#include "EBMSnowRide.h"
#include "../EBMCoilAnim.h"
#include "../EBMWorld.h"
#include "Engine/World.h"
#include "EngineGlobals.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if __has_include("../Journey/EBMJourney.h")
#include "../Journey/EBMJourney.h"
#endif

namespace EBMSnow
{
EBMSkiEquipment::Kit Kit(const AEBMCharacter& Hero)
{
    const auto* R=Hero.Inventory.Find(TEXT("Rental ski kit"));
    const auto* O=Hero.Inventory.Find(TEXT("Owned ski kit"));
    return {R?(*R>0?*R:-1):0,O?(*O>0?*O:-1):0};
}

void Hide(const FParts& Bits)
{
    for(const auto& Side:Bits) for(const auto& Bit:Side)
        if(auto* Part=Bit.Get()) Part->SetVisibility(false,false);
}

void Stow(AEBMCharacter& Hero)
{
#if __has_include("../BandShot/EBMBandShot.h")
    Hero.BandShot.Clear();
#endif
    if(auto* Anim=UEBMCoilAnim::Find(Hero)) Anim->Snow.Stow();
    // Also hide the old placement fallback when a ride skips controller Tick.
    TInlineComponentArray<UStaticMeshComponent*> Parts(&Hero);
    for(auto* Part:Parts) if(Part && Part->ComponentHasTag(TEXT("EBM_SKI_KIT_VISUAL")))
        Part->SetVisibility(false,false);
}

bool FHost::Start(USkeletalMeshComponent* Body,bool bSeat)
{
    if(bLive || !FParse::Param(FCommandLine::Get(),TEXT("EBMCoilSkiMotion")) ||
       !IsValid(Body) || !Body->GetWorld() || Body->GetWorld()->GetNetMode()!=NM_Standalone ||
       !Driver.Enable(Body,bSeat)) return false;
    Mesh=Body;
    bRider=bSeat;
    bLive=true;
    return true;
}

void FHost::Release()
{
    if(auto* B=Board.Get()) B->StopFollowing();
    Board.Reset();
    Driver.ReleaseKit();
    Observed=Presented=MAX_uint64;
    bMovingKit=false;
    bFresh=true;
}

void FHost::Stow()
{
    if(auto* Body=Mesh.Get();!bRider && Body && Board.IsValid())
        if(auto* Hero=Cast<AEBMCharacter>(Body->GetOwner()))
        {
            CoilSki::FObservation Quiet;
            Quiet.Equipment=CoilSki::Kit::Stowed;
            Driver.Observe(*Hero,Quiet,0.f);
        }
    bMovingKit=false;
    bFresh=true;
    Observed=MAX_uint64;
}

static CoilSki::FContact FloorAt(AEBMCharacter& Hero,const FVector& Start,const FVector& End)
{
    FHitResult Hit;
    const FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMSkiPosePlane),false,&Hero);
    if(!Hero.GetWorld()->LineTraceSingleByProfile(Hit,Start,End,TEXT("Pawn"),Q) ||
       Hit.bStartPenetrating || !Hero.GetCharacterMovement()->IsWalkable(Hit)) return {};
    return {Hit.ImpactPoint,Hit.ImpactNormal.GetSafeNormal(),true};
}

static void Contacts(AEBMCharacter& Hero,CoilSki::FObservation& E)
{
    const auto* M=Hero.GetCharacterMovement();
    const FVector Z=FVector::UpVector;
    const FVector Foot=Hero.GetActorLocation()-Z*Hero.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(M->IsMovingOnGround() && M->CurrentFloor.IsWalkableFloor())
    {
        const auto& Centre=M->CurrentFloor.HitResult;
        E.Centre={Centre.ImpactPoint,Centre.ImpactNormal.GetSafeNormal(),true};
        for(int32 I=0;I<2;++I)
        {
            const FVector P=Foot+Hero.GetActorRightVector()*(I?15.:-15.);
            E.UnderSki[I]=FloorAt(Hero,P+Z*34.,P-Z*40.);
        }
        // Powder needs an explicit off-piste classification. No deduction
        // from the generic white terrain, a material, or elevation.
        if(const auto* Ground=Centre.GetActor())
            E.OffPisteSnow=Ground->ActorHasTag(TEXT("EBM_OFF_PISTE_POWDER"));
    }
    else if(M->IsFalling() && M->Velocity.Z<0.)
    {
        const FVector Predicted=Foot+FVector(M->Velocity.X,M->Velocity.Y,0.)*.20;
        const auto Ground=FloorAt(Hero,Predicted+Z*36.,Predicted-Z*410.);
        const float Eta=CoilSki::TouchdownSeconds(Foot,M->Velocity,M->GetGravityZ(),Ground);
        if(Eta>=0.f && FMath::Abs(Eta-.20f)*M->Velocity.Size2D()<=85.) E.SecondsToGround=Eta;
    }
}

bool FHost::Follow(UAnimInstance& Owner,AEBMCharacter& Hero,const FParts& Parts,bool Mounted,
                   float Forward,float Right,bool Brake,bool ExternalHold,float Lip,float Dt)
{
    if(!IsInGameThread() || bRider) return false;
    auto* Body=Hero.GetMesh();
#if __has_include("../BandShot/EBMBandShot.h")
    if(Mounted) Hero.BandShot.Clear();
#endif
    auto* PC=Cast<AEBMController>(Hero.GetController());
    const auto* Move=Hero.GetCharacterMovement();
    if(!IsValid(Body) || !Move || !PC || !PC->IsLocalController() || PC->GetPawn()!=&Hero ||
       !Kit(Hero).HasKit() || ExternalHold || Hero.IsHidden() || Hero.GetAttachParentActor() ||
       !Body->IsVisible() || !Hero.GetActorEnableCollision() || Hero.Bands<=0 || Hero.bWaitingAfterWorldFall ||
       Hero.RoofPhase!=AEBMCharacter::ERoofPhase::None || Hero.bCharging || Hero.bGrappling ||
       Hero.bHeroPalettePicker || PC->StretchOwner.Get()==&Hero || PC->StretchFlightOwner.Get()==&Hero ||
       (!Mounted && !Move->IsMovingOnGround()) || (!Move->IsMovingOnGround() && !Move->IsFalling()))
    {
        Stow();
        Hide(Parts);
        return true;
    }
    if(!bLive || Body!=Mesh.Get() || Body->GetAnimInstance()!=&Owner) return false;
    auto* First=Cast<UEBMSnowBoard>(Parts[0][0].Get());
    if(!IsValid(First)) return false;
    if(First!=Board.Get())
    {
        Release();
        if(!Driver.BindKit(Parts)) return false;
        Board=First;
        First->Follow(*Body,FSimpleDelegate::CreateWeakLambda(&Owner,[this](){Present();}));
    }
    if(Observed==GFrameCounter) return bMovingKit;
    FGuid Session;
#if __has_include("../Journey/EBMJourney.h")
    if(auto* Run=UEBMJourney::Find(Hero)) Session=Run->Ticket().Session;
#endif
    const FVector Here=Hero.GetActorLocation();
    CoilSki::FObservation E;
    E.Reset=bFresh || Session!=LastSession || FVector::DistSquared(Here,LastPosition)>600.*600.;
    E.Equipment=CoilSki::Presentation(true,false,Mounted);
    E.Forward=FMath::Clamp(Forward,-1.f,1.f);
    E.Right=FMath::Clamp(Right,-1.f,1.f);
    E.Brake=Brake || Forward<-.18f;
    E.Anticipation=Lip;
    if(Mounted) Contacts(Hero,E);
    LastPosition=Here;
    LastSession=Session;
    bFresh=false;
    Observed=GFrameCounter;
    bMovingKit=Driver.Observe(Hero,E,Dt);
    return bMovingKit;
}

void FHost::Capture(CoilSki::FOverlay& Layer,bool bBodyBusy)
{
    Layer.Clear();
    if(!bLive) return;
    if(bBodyBusy || Observed!=GFrameCounter)
    {
        if(!bRider && bMovingKit) Stow();
        return;
    }
    if(bRider || bMovingKit) Driver.Capture(Layer);
}

void FHost::Present()
{
    if(!bLive || !bMovingKit || Presented==GFrameCounter) return;
    if(Observed!=GFrameCounter || !Mesh.IsValid() || !Mesh->IsVisible())
    {
        Stow();
        return;
    }
    Presented=GFrameCounter;
    if(!Driver.Present()) Release();
}

void FHost::ObserveSeat(const CoilSki::Seat& State)
{
    if(bLive && bRider && Driver.ObserveSeat(State)) Observed=GFrameCounter;
}

void Seat(AEBMCharacter& Hero,USkinnedMeshComponent* Rider,AActor* Carrier,CoilSki::Ride Kind,
          double Elapsed,double BoardSeconds,double Rising,bool Cleared)
{
    auto* Body=Cast<USkeletalMeshComponent>(Rider);
    if(!IsValid(Body) || Body==Hero.GetMesh() || Body->GetOwner()!=&Hero || !IsValid(Carrier) ||
       Hero.GetAttachParentActor()!=Carrier || Hero.GetMesh()->IsVisible() || !FMath::IsFinite(Elapsed)) return;
    auto* Anim=Cast<UEBMCoilAnim>(Body->GetAnimInstance());
    if(!Anim || !Anim->Snow.Passenger()) return;
    CoilSki::Seat S;
    S.Confirmed=true;
    S.Vehicle=Kind;
    S.State=CoilSki::Stage::Riding;
    S.SeatedSeconds=float(FMath::Max(0.,Elapsed-BoardSeconds));
    if(BoardSeconds>0. && Elapsed<BoardSeconds)
    {
        S.State=CoilSki::Stage::Boarding;
        S.Progress=float(FMath::Clamp(Elapsed/BoardSeconds,0.,1.));
    }
    else if(Cleared && Rising>=0.)
    {
        S.State=CoilSki::Stage::Rising;
        S.Progress=float(FMath::Clamp(Rising,0.,1.));
        S.ExitCleared=true;
    }
    Anim->Snow.ObserveSeat(S);
}
}
#endif
