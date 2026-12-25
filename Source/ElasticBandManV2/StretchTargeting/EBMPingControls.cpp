#include "../EBMWorld.h"
#if __has_include("../EBMStartMenu.h")
#include "../EBMStartMenu.h"
#endif
#include "EBMPingMovement.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "../EBMAdventureRules.h"

bool AEBMController::UnifiedStretchEnabled()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("EBMUnifiedStretch"));
    return Enabled;
}
void AEBMController::TickLocationFlight(AEBMCharacter& Hero)
{
    auto* Move=Cast<UEBMPingMovement>(Hero.GetCharacterMovement());
    if(!Move)return;
    if(Hero.Bands<=0||Hero.bWaitingAfterWorldFall||Hero.GetAttachParentActor()){
        Move->InterruptPing();StretchFlightOwner.Reset();bPingNeedsLesson=false;return;
    }
    if(StretchFlightOwner.Get()==&Hero){
        if(bPingNeedsLesson&&Hero.GetActorLocation().Z>PingLaunchZ+25.&&Move->IsFalling()){
            Hero.RecordStarter(EBMAdventure::Lesson::Launch);bPingNeedsLesson=false;
        }
        if(!Move->InPing()&&Move->IsMovingOnGround()){StretchFlightOwner.Reset();bPingNeedsLesson=false;}
    }
}
void AEBMController::ResetLocationPing()
{
    if(PingSource==EPingSource::Pointer&&!bLeftHeld)bLeftOrbit=false;
    PingSource=EPingSource::None;
    PingFinger=INDEX_NONE;
    PressedHero.Reset();
    PingDriver.Reset();
    StretchOwner.Reset();
    StretchChargeFraction=0;
}

void AEBMController::CancelLocationPing()
{
    ResetLocationPing();
    bWaitForRelease=true;bPingMousePress=bPingMouseSeen=bPingShortTapPending=false;
}

void AEBMController::FlushPressedKeys()
{
    // Focus loss often synthesises key-up events. They must never launch.
    if(UnifiedStretchEnabled())CancelLocationPing();
    Super::FlushPressedKeys();
}

void AEBMController::OnUnPossess()
{
    if(UnifiedStretchEnabled())CancelLocationPing();
    if(auto* Hero=Cast<AEBMCharacter>(GetPawn()))
        if(auto* Move=Cast<UEBMPingMovement>(Hero->GetCharacterMovement())) Move->InterruptPing();
    StretchFlightOwner.Reset();
    Super::OnUnPossess();
}

void AEBMController::ReadLocationPing(AEBMCharacter& Hero,float Dt,bool bHasMouse,FVector2D Cursor,
                                       bool bMouse,bool bOtherAction,int32 W,int32 H)
{
    using EBMStretchTarget::Phase;
    using EBMStretchTarget::Release;

    if(!UnifiedStretchEnabled())return;
    const bool bKey=IsInputKeyDown(EKeys::V);
    const bool bTrigger=IsInputKeyDown(EKeys::Gamepad_RightTrigger);
    int32 Finger=INDEX_NONE;
    for(int32 I=0;I<10;++I)
    {
        if(!CompactTouchEnabled()||bCompactGrapple||!TouchDown[I]||TouchRole[I]!=4) continue;
        if(Finger!=INDEX_NONE) bOtherAction=true;
        Finger=I;
    }
    const int32 Held=int32(bMouse)+int32(bKey)+int32(bTrigger)+int32(Finger!=INDEX_NONE);
    if(bWaitForRelease)
    {
        bWaitForRelease=Held!=0;
        return;
    }
    if(!Held&&PingSource==EPingSource::None){
        if(bPingShortTapPending&&!bWaitForRelease&&!bOtherAction&&bHasMouse&&W>0&&H>0&&
           IsLocalController()&&Hero.HasAuthority()&&GetWorld()&&!IsMoveInputIgnored()&&!GetWorld()->IsPaused()&&!Hero.bWaitingAfterWorldFall&&Hero.Bands>0)
            ClickAt(PingPressPoint.X,PingPressPoint.Y);
        bPingShortTapPending=false;return;
    }
    // An unbound controller axis or a popped modal cannot manufacture a
    // second gesture from the tail of a previous one.
    if(W<=0||H<=0||!IsLocalController()||!Hero.HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||
       IsMoveInputIgnored()||IsLookInputIgnored()||Hero.Bands<=0||Hero.bWaitingAfterWorldFall||Hero.GetAttachParentActor()||
       Hero.bGrappling||Hero.bCharging||bOtherAction||Held>1||
       IsInputKeyDown(EKeys::Escape)||IsInputKeyDown(EKeys::Gamepad_FaceButton_Right))
    {
        CancelLocationPing();
        return;
    }

    const FVector2D Centre(W*.5,H*.5);
    const bool bStart=PingSource==EPingSource::None;
    if(bStart)
    {
        if(bMouse)
        {
            if(!bHasMouse||WasMouse) { CancelLocationPing(); return; }
            const bool bRightStrip=Cursor.X>W-100;
            if(Cursor.Y>H-62||(Cursor.X<100&&Cursor.Y>H-263&&Cursor.Y<H-215)||
               (bRightStrip&&Cursor.Y>H-210&&Cursor.Y<H-105))
            {
                ClickAt(Cursor.X,Cursor.Y);
                CancelLocationPing();
                return;
            }
            if((bRightStrip&&Cursor.Y>H-265)||(Cursor.X<120&&Cursor.Y>H-210))
            {
                // The other touch chrome must never become an aim surface.
                CancelLocationPing();
                return;
            }
            PingSource=EPingSource::Pointer; // existing compact elastic bubble is the dedicated touch control
            bPingMouseSeen=true;bPingShortTapPending=false;
        }
        else if(bKey) PingSource=EPingSource::Key;
        else if(bTrigger) PingSource=EPingSource::Trigger;
        else if(Finger!=INDEX_NONE)
        {
            PingFinger=Finger;
            PingSource=EPingSource::Touch;
        }
        else return;
        PreviousCursor=Cursor;
        PressedHero=&Hero;
        PingPoint=Centre;
        PingDriver.Begin(Cursor,true,PingSource!=EPingSource::Pointer);
    }

    const bool bMouseOwner=PingSource==EPingSource::Pointer||PingSource==EPingSource::Button;
    const bool bHeld=(bMouseOwner&&bMouse)||(PingSource==EPingSource::Key&&bKey)||
        (PingSource==EPingSource::Trigger&&bTrigger)||
        (PingSource==EPingSource::Touch&&PingFinger==Finger);
    if(PressedHero.Get()!=&Hero||(bMouseOwner&&!bHasMouse)||(!bHeld&&Held))
    {
        CancelLocationPing();
        return;
    }

    const int32 Skill=Hero.Level(EEBMSkill::Elasticity);
    if(bHeld)
    {
        if(PingSource==EPingSource::Pointer) PingPoint=Cursor;
        if(PingSource==EPingSource::Key) PingPoint=bHasMouse?Cursor:Centre;
        if(PingSource==EPingSource::Trigger)
        {
            // Existing private PlayerTick owns right-stick camera movement; do not double-apply it.
            PingPoint=Centre;
        }
        if(PingSource==EPingSource::Button&&FVector2D::Distance(Cursor,PreviousCursor)>0.5)
            PingPoint=Cursor;
        if(PingSource==EPingSource::Touch)
        {
            const FVector2D Tip=TouchPrev[PingFinger];
            if(FVector2D::Distance(Tip,TouchStart[PingFinger])>10)
                PingPoint=FVector2D(Tip.X,FMath::Max(0.0,Tip.Y-36.0));
        }

        const Phase Current=PingDriver.Update(Hero,*this,PingPoint,bStart?0.f:Dt,Skill,true);
        if(Current==Phase::Orbit){
            bLeftOrbit=true;FVector2D D=Cursor-PreviousCursor;
            // Preserve the private non-inverted showcase camera gain.
            if(FParse::Param(FCommandLine::Get(),TEXT("EBMStartMenu"))||FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase")))
                D=FVector2D(-FMath::Clamp(D.X,-240.,240.),-FMath::Clamp(D.Y,-240.,240.))*(.35/.18);
            ApplyLook(D.X,D.Y);
        }
        PreviousCursor=Cursor;
        if(Current==Phase::Charging)
        {
            if(!Hero.GetCharacterMovement()->IsMovingOnGround())
            {
                CancelLocationPing();
                return;
            }
            StretchOwner=&Hero;
            StretchChargeFraction=float(PingDriver.Charge());
        }
        return;
    }

    // A release outside the viewport is cancellation. An early drag may
    // still own the camera, but it never clicks when it ends.
    const auto Before=PingDriver.State();
    const auto Decision=PingDriver.Finish(Hero,*this,
        PingSource==EPingSource::Pointer?Cursor:PingPoint,Skill,true);
    ResetLocationPing();
    if(Decision.Action==Release::Click)
    {
        ClickAt(Cursor.X,Cursor.Y);
        return;
    }
    if(Decision.Action==Release::Launch)
    {
        auto* Move=Cast<UEBMPingMovement>(Hero.GetCharacterMovement());
        if(Move&&Move->BeginPing(Decision.Plan))
        {
            StretchFlightOwner=&Hero;StretchFlightStarted=GetWorld()->GetTimeSeconds();PingLaunchZ=Hero.GetActorLocation().Z;bPingNeedsLesson=true;
#if __has_include("../EBMStartMenu.h")
            if(UEBMStartMenu::AwaitLaunch(Hero))bPingNeedsLesson=false;
#endif
            Hero.Target=nullptr;
            Hero.PendingSpecial.Reset();
            return;
        }
        Hero.Notify(TEXT("Landing changed. Aim again."));
    }
    else if(Before==Phase::Charging)
    {
        Hero.Notify(Decision.Plan.State==EBMStretchTarget::Result::Charging?
            TEXT("Hold longer to reach that mark"):EBMStretchNative::Label(Decision.Plan.State));
    }
}

void AEBMController::DrawLocationPing(AHUD& HUD)
{
    auto* Hero=Cast<AEBMCharacter>(GetPawn());
    if(!Hero||Hero->GetAttachParentActor()||IsMoveInputIgnored()||GetWorld()->IsPaused()) return;
    int32 W=0,H=0; GetViewportSize(W,H);
    if(W<=0||H<=0) return;
    if(!CompactTouchEnabled())
        HUD.DrawText(bUsingGamepad?TEXT("Hold RT: aim stretch"):TEXT("Hold left mouse or V: aim stretch"),EBMStretchNative::Yellow(),W-255,H-300,GEngine?GEngine->GetSmallFont():nullptr,.85f);
    if(StretchOwner.Get()==Hero&&PingDriver.State()==EBMStretchTarget::Phase::Charging)
        EBMStretchNative::Draw(HUD,*this,PingDriver.Preview());
    else if(auto* Move=Cast<UEBMPingMovement>(Hero->GetCharacterMovement()))
        if(Move->InPing()) EBMStretchNative::Draw(HUD,*this,Move->Destination(),true);
}

