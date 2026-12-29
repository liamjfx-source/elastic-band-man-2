#include "FirePractice/EBMFirePractice.h"

#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace EBMFireDrill
{
    constexpr double Room=1050.;
    constexpr double Reach=204.;
    constexpr double Hose=520.;

    bool Enabled()
    {
        static const bool EnabledFlag=FParse::Param(FCommandLine::Get(),TEXT("EBMFirePractice"));
        return EnabledFlag;
    }

    bool RoutesE()
    {
        static const bool RouteFlag=FParse::Param(FCommandLine::Get(),TEXT("EBMPracticeRouteE"));
        return RouteFlag && Enabled();
    }

    bool Plausible(const FEBMPracticeReading& R)
    {
        return R.bBound && R.bCanPractice &&
            !(R.bOnRack && (R.Holder || R.bSpraying)) &&
            !(R.bTargetLit && R.bOutByThisBottle) &&
            !(R.bSpraying && (!R.bPinOut || !R.Holder));
    }
}

AEBMFirePractice::AEBMFirePractice()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PracticeSocket")));
    Board=CreateDefaultSubobject<UTextRenderComponent>(TEXT("PracticeBoard"));
    Board->SetupAttachment(GetRootComponent());
    Board->SetMobility(EComponentMobility::Movable);
    Board->SetRelativeLocation(FVector(0,0,78));
    Board->SetHorizontalAlignment(EHTA_Center);
    Board->SetVerticalAlignment(EVRTA_TextCenter);
    Board->SetWorldSize(7.0f);
    Board->SetTextRenderColor(FColor(153,244,219));
    Board->SetCastShadow(false);
    Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Board->SetGenerateOverlapEvents(false);
    Board->SetCanEverAffectNavigation(false);
    Board->SetVisibility(false);
}

void AEBMFirePractice::BeginPlay()
{
    Super::BeginPlay();
    bRoute=EBMFireDrill::RoutesE();
    bEnabled=EBMFireDrill::Enabled() && GetNetMode()==NM_Standalone &&
        IsValid(Bottle.Get()) && IsValid(Bracket.Get()) && IsValid(PracticeTarget.Get()) &&
        Bottle!=PracticeTarget && Bracket!=PracticeTarget;
    SetActorTickEnabled(bEnabled);
}

bool AEBMFirePractice::Available(const APawn& Hero) const
{
    const UWorld* World=GetWorld();
    return bEnabled && World && !World->IsPaused() &&
        Hero.IsLocallyControlled() && Hero.GetWorld()==World &&
        IsValid(Bottle.Get()) && IsValid(Bracket.Get()) && IsValid(PracticeTarget.Get()) &&
        Bottle->GetWorld()==World && Bracket->GetWorld()==World && PracticeTarget->GetWorld()==World &&
        FVector::DistSquared(Hero.GetActorLocation(),GetActorLocation())<=FMath::Square(EBMFireDrill::Room);
}

bool AEBMFirePractice::FacingRack(APlayerController& PC, APawn& Hero) const
{
    const FVector Socket=GetActorLocation();
    if(FVector::DistSquared(Socket,Hero.GetActorLocation())>FMath::Square(EBMFireDrill::Reach))return false;
    FVector Eye;
    FRotator Look;
    PC.GetPlayerViewPoint(Eye,Look);
    if(FVector::DotProduct(Look.Vector(),(Socket-Eye).GetSafeNormal())<0.950)return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPracticeRack),false,&Hero);
    Q.AddIgnoredActor(Bottle.Get());
    Q.AddIgnoredActor(Bracket.Get());
    return !GetWorld()->LineTraceTestByChannel(Hero.GetPawnViewLocation(),Socket,ECC_Visibility,Q) &&
        !GetWorld()->LineTraceTestByChannel(Eye,Socket,ECC_Visibility,Q);
}

bool AEBMFirePractice::OnTarget(const FEBMPracticeReading& R, APawn& Hero) const
{
    if(R.JetDirection.ContainsNaN() || R.Nozzle.ContainsNaN() || R.TargetSpot.ContainsNaN() ||
        FVector::DistSquared(R.Nozzle,Hero.GetActorLocation())>FMath::Square(205.))return false;
    const FVector Line=R.TargetSpot-R.Nozzle;
    if(Line.SizeSquared()>FMath::Square(EBMFireDrill::Hose) ||
        FVector::DotProduct(Line.GetSafeNormal(),R.JetDirection.GetSafeNormal())<0.94)return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EBMPracticeJet),false,&Hero);
    Q.AddIgnoredActor(Bottle.Get());
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,R.Nozzle,R.TargetSpot,ECC_Visibility,Q) ||
        Hit.GetActor()==PracticeTarget.Get();
}

bool AEBMFirePractice::Route(APlayerController& PC)
{
    if(!EBMFireDrill::RoutesE() || !PC.GetWorld() || !PC.IsLocalController() ||
        !PC.WasInputKeyJustPressed(EKeys::E))return false;
    auto* Hero=PC.GetPawn();
    if(!IsValid(Hero))return false;
    // More than one live rack in this room is an ambiguous binding. Preserve ordinary Use.
    AEBMFirePractice* Found=nullptr;
    for(TActorIterator<AEBMFirePractice> It(PC.GetWorld());It;++It)
    {
        if(!It->Available(*Hero))continue;
        if(Found)return false;
        Found=*It;
    }
    if(!Found || !Found->bRoute)return false;
    const FEBMPracticeReading R=Found->ReadSet(Hero);
    return EBMFireDrill::Plausible(R) && Found->Press(PC,*Hero,R);
}

bool AEBMFirePractice::Press(APlayerController& PC, APawn& Hero, const FEBMPracticeReading& R)
{
    if(bPendingStop || R.bSpraying)return false;
    const bool Face=FacingRack(PC,Hero);
    using EAction=EEBMPracticeAction;
    if(R.bOnRack && Face && R.bTargetLit && !R.bPinOut)
    {
        if(!RequestSet(&Hero,EAction::Take))return false;
        SessionPawn=&Hero;
        bReadyOnRack=bLastLit=true;
        return true;
    }
    if(R.Holder.Get()!=&Hero)return false;
    if(Face)return RequestSet(&Hero,EAction::HangUp);
    if(!R.bTargetLit || !OnTarget(R,Hero))return false;
    if(!R.bPinOut)return RequestSet(&Hero,EAction::Unpin);
    Sprayer=&Hero;
    bPendingStop=true;
    if(RequestSet(&Hero,EAction::BeginSpray))return true;
    bPendingStop=false;
    Sprayer.Reset();
    return false;
}

void AEBMFirePractice::StopFlow()
{
    if(!bPendingStop)return;
    bPendingStop=false;
    APawn* Original=Sprayer.Get();
    Sprayer.Reset();
    // The private graph retains the original interactor for the case of a lost pawn.
    RequestSet(Original,EEBMPracticeAction::EndSpray);
}

void AEBMFirePractice::Caption(const FString& NewText)
{
    if(LastCaption==NewText)return;
    LastCaption=NewText;
    Board->SetText(FText::FromString(NewText));
    Board->SetVisibility(!NewText.IsEmpty());
}

void AEBMFirePractice::Forget()
{
    StopFlow();
    SessionPawn.Reset();
    bReadyOnRack=bCarried=bRemovedPin=bHadStream=bLastLit=bOut=false;
    StreamSeconds=ThanksRemaining=0;
    Caption(FString());
}

void AEBMFirePractice::EndPlay(const EEndPlayReason::Type Reason)
{
    bEnabled=false;
    StopFlow();
    Super::EndPlay(Reason);
}
void AEBMFirePractice::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    APawn* Hero=IsValid(PC)?PC->GetPawn():nullptr;
    if(!IsValid(Hero) || !Available(*Hero))
    {
        Forget();
        return;
    }
    if(SessionPawn.Get()!=Hero)
    {
        Forget();
        SessionPawn=Hero;
    }
    const FEBMPracticeReading R=ReadSet(Hero);
    if(!EBMFireDrill::Plausible(R) || (R.Holder && R.Holder.Get()!=Hero))
    {
        Forget();
        return;
    }
    const bool Aimed=R.Holder.Get()==Hero && OnTarget(R,*Hero);
    if(bPendingStop && (Hero!=Sprayer.Get() || !PC->IsInputKeyDown(EKeys::E) ||
        !Aimed || !R.bPinOut || !R.bTargetLit))
        StopFlow();
    // The nozzle may already be parked by the same event that turns the flame off.
    // Accept contact from the immediately preceding, uninterrupted frame only.
    if(DeltaSeconds>0.20f)bHadStream=false;
    const float Step=FMath::Clamp(DeltaSeconds,0.f,0.10f);
    UpdateLesson(R,*Hero,Aimed,Step);

    // Follow the focus of the lesson so children can read the tip while facing away from the rack.
    const bool Follow=R.Holder.Get()==Hero && bCarried && R.bTargetLit &&
        !R.TargetSpot.ContainsNaN() &&
        FVector::DistSquared(R.TargetSpot,GetActorLocation())<FMath::Square(EBMFireDrill::Room);
    const FVector Sign=(Follow ? R.TargetSpot : GetActorLocation())+FVector(0,0,78);
    FVector Eye;
    FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    Board->SetWorldLocationAndRotation(Sign,(Eye-Sign).Rotation());
    if(ThanksRemaining>0.f)
        Caption(TEXT("Practice complete! The kit is back.\nReal fire? Get out and tell an adult."));
    else if(R.bOnRack && (!R.bTargetLit || R.bPinOut))
        Caption(TEXT("Practice station resting.\nReal fire? Get out and tell an adult."));
    else if(R.bOnRack)
        Caption(bRoute ? TEXT("Rui's practice station\nLook here and tap E to borrow the kit.\nReal fire? Get out and tell an adult.") :
            TEXT("Rui's practice station\nBorrow the practice kit from its hook.\nReal fire? Get out and tell an adult."));
    else if(R.Holder.Get()!=Hero)
        Caption(TEXT("Please wait for the practice kit."));
    else if(!R.bTargetLit || !bCarried)
        Caption(bRoute ? TEXT("Look at the hook and tap E to return.") : TEXT("Put the practice kit back on its hook."));
    else if(!Aimed)
        Caption(TEXT("Face the practice target nearby.\nKeep the path clear."));
    else if(!R.bPinOut)
        Caption(bRoute ? TEXT("Tap E to free the practice pin.") : TEXT("Use the kit's practice pin."));
    else if(!R.bSpraying)
        Caption(TEXT("Hold E on the practice target."));
    else
        Caption(StreamSeconds>=0.55f ? TEXT("Good aim! Keep holding.") : TEXT("Keep the stream on the target."));
}

void AEBMFirePractice::UpdateLesson(const FEBMPracticeReading& R, APawn& Hero, bool Aimed, float DeltaSeconds)
{
    ThanksRemaining=FMath::Max(0.f,ThanksRemaining-DeltaSeconds);
    if(R.bOnRack)
    {
        if(bOut && !R.bTargetLit)
        {
            ThanksRemaining=6.f;
            UE_LOG(LogTemp,Display,TEXT("EBM_FIRE_PRACTICE attended pin flow credited-out returned"));
        }
        bReadyOnRack=R.bTargetLit && !R.bPinOut;
        bCarried=bRemovedPin=bHadStream=bOut=false;
        StreamSeconds=0.f;
    }
    else if(R.Holder.Get()==&Hero)
    {
        ThanksRemaining=0.f;
        if(bReadyOnRack && !R.bPinOut && R.bTargetLit)bCarried=true;
        bReadyOnRack=false;
        if(bCarried && R.bPinOut && R.bTargetLit)bRemovedPin=true;
        if(!R.bPinOut)bRemovedPin=false;
        // Only the station's confirmed transition counts. Never put out its flame here.
        if(bLastLit && !R.bTargetLit && R.bOutByThisBottle && bHadStream &&
            bCarried && R.bPinOut && bRemovedPin)bOut=true;
        if(R.bTargetLit)bOut=false;
        bHadStream=bRemovedPin && R.bSpraying && Aimed && R.bTargetLit;
        StreamSeconds=bHadStream ? FMath::Min(2.f,StreamSeconds+DeltaSeconds) : 0.f;
    }
    else
    {
        // A dropped or exchanged bottle needs a fresh pickup.
        bReadyOnRack=bCarried=bRemovedPin=bHadStream=bOut=false;
        StreamSeconds=0.f;
    }
    bLastLit=R.bTargetLit;
}
