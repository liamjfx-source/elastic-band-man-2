#include "EBMTugGate.h"
#include "EBMTugCourse.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool UEBMTugGate::Enabled()
{
    static const bool On=FParse::Param(FCommandLine::Get(),TEXT("EBMTugGate"));
    return On && EBMReach::FHand::Enabled() && EBMCoilRoll::FRoll::Enabled() && EBMJourney::Enabled();
}

UEBMTugGate* UEBMTugGate::Find(AEBMCharacter& H)
{
    auto* W=H.GetWorld();
    return Enabled() && W && W->GetNetMode()==NM_Standalone && !W->bIsTearingDown &&
        H.HasAuthority() && H.IsLocallyControlled()?W->GetSubsystem<UEBMTugGate>():nullptr;
}

TStatId UEBMTugGate::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMTugGate,STATGROUP_Tickables);
}

void UEBMTugGate::Deinitialize()
{
    if(Stand) Stand->Clear();
    Stand.Reset();
    Super::Deinitialize();
}

bool UEBMTugGate::Placed(AEBMCharacter& H) const
{
    return Stand && Stand->Owns(H);
}

bool UEBMTugGate::Raised(AEBMCharacter& H) const
{
    return Placed(H) && Stand->Open;
}

FString UEBMTugGate::Place(AEBMCharacter& H)
{
    auto* Cap=H.GetCapsuleComponent();
    auto* Run=UEBMJourney::Find(H);
    const auto* M=H.GetCharacterMovement();
    if(Find(H)!=this || Placed(H) || !EBMBook::Ready(H) || !EBMTug::NearTent(H) || !Run ||
       !Cap || !M || !M->CurrentFloor.IsWalkableFloor() || !Cap->IsQueryCollisionEnabled() ||
       H.ReachHand.Active() || H.bIsCrouched || Cap->GetCollisionObjectType()!=ECC_Pawn ||
       !FMath::IsNearlyEqual(double(Cap->GetScaledCapsuleRadius()),38.,1.) ||
       Cap->GetScaledCapsuleHalfHeight()<82. || H.GetActorLocation().ContainsNaN())
        return TEXT("Stand still on level ground near the tent.");
    if(Stand){Stand->Clear();Stand.Reset();}
    auto Kit=MakeShared<EBMTug::FStand>();
    Kit->Player=&H;
    Kit->Session=Run->Ticket().Session;
    // Aim straight ahead first. A small yaw adjustment keeps the handle in sight.
    bool Room=false;
    for(const double Angle:{0.,12.,-12.,24.,-24.})
        if(Kit->Corridor(H,Angle)){Room=true;break;}
    if(!Room) return TEXT("Face a clear flat stretch of grass. Try a few steps away from the tent.");
    UStaticMesh* Parts[UE_ARRAY_COUNT(EBMTug::Shapes)]{};
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(EBMTug::Shapes));++I)
    {
        const auto Name=FString::Printf(TEXT("/Game/Generated/TugGate/T01/SM_%s.SM_%s"),
            EBMTug::Shapes[I],EBMTug::Shapes[I]);
        Parts[I]=LoadObject<UStaticMesh>(nullptr,*Name);
        if(!Parts[I]) return TEXT("The camp gate is missing a piece.");
    }
    if(!Kit->Make(H,Parts) || !Kit->Intact(H,true))
    {
        Kit->Clear();
        return TEXT("Try another patch of grass.");
    }
    Stand=Kit;
    return TEXT("Close the book. Stand still and tap the gold ring or aim and use it.");
}

FString UEBMTugGate::Pack(AEBMCharacter& H)
{
    if(!Placed(H) || H.ReachHand.Active() || !EBMBook::Ready(H)) return TEXT("Stop in the open to pack up.");
    const auto P=Stand->Local(H.GetActorLocation());
    if(FMath::Abs(P.X)<150. && FMath::Abs(P.Y)<206.) return TEXT("Step clear of the gate first.");
    Stand->Clear();
    Stand.Reset();
    return TEXT("Packed! Put the gate up again whenever you like.");
}

bool UEBMTugGate::Offer(AEBMCharacter& H,AActor*& Fixture,FVector& Point) const
{
    if(!Placed(H) || Stand->Open || !Stand->Intact(H,false)) return false;
    const auto P=Stand->Local(H.GetActorLocation());
    if(P.X> -300. || FMath::Abs(P.Y)>186. || FMath::Abs(P.Z-90.)>38.) return false;
    Fixture=Stand->Frame.Get();
    Point=Stand->At(EBMTug::Handle);
    return true;
}

bool UEBMTugGate::Pull(AEBMCharacter& H,AActor* Fixture,const FVector& From,const FVector& To,double Alpha)
{
    if(!Placed(H) || !Fixture || Fixture!=Stand->Frame.Get() || !Stand->Intact(H,false) ||
       !FMath::IsFinite(Alpha) || Alpha<0. || Alpha>1. || !AEBMController::CanReach(H) ||
       !H.ReachHand.Active() || !Stand->Art[2]->GetComponentLocation().Equals(From,.6) ||
       !Stand->At(EBMTug::Handle-FVector(64.*Alpha,0.,0.)).Equals(To,.6)) return false;
    Stand->LastPull=GetWorld()->GetTimeSeconds();
    Stand->Pose(Alpha);
    if(!Stand->Open && Alpha>=1.)
    {
        Stand->Barriers[3]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Stand->Open=true;
        Stand->Art[4]->SetVisibility(true);
        H.Notify(TEXT("Walk straight under the arrows. You'll curl up and roll!"));
    }
    return true;
}

void UEBMTugGate::Tick(float Seconds)
{
    if(!Stand || !GetWorld() || GetWorld()->IsPaused()) return;
    auto* H=Stand->Player.Get();
    const double Now=GetWorld()->GetTimeSeconds();
    const bool Check=Now>=Stand->NextCheck;
    if(!H || Find(*H)!=this || H->Bands<=0 || !Stand->Intact(*H,Check) ||
       FVector::DistSquared(Stand->Basis.GetLocation(),H->GetActorLocation())>3600.*3600.)
    {
        Stand->Clear();
        Stand.Reset();
        return;
    }
    if(Check) Stand->NextCheck=Now+.30;
    if(!Stand->Open)
    {
        // A cancelled cast can unwind only while the barrier never opened.
        if(Stand->LastPull>=0. && !H->ReachHand.Active())
        {
            Stand->Pose(0.);
            Stand->LastPull=-1.;
        }
        return;
    }
    if(!Stand->Won) Stand->Observe(*H,Now);
}

