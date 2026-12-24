#include "../EBMWorld.h"
#if __has_include("../EBMStartMenu.h")
#include "../EBMStartMenu.h"
#endif
#include "EBMPingMovement.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

void AEBMController::ResetLocationPing()
{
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
    bWaitForRelease=true;
}

void AEBMController::FlushPressedKeys()
{
    // Focus loss often synthesises key-up events. They must never launch.
    CancelLocationPing();
    Super::FlushPressedKeys();
}

void AEBMController::OnUnPossess()
{
    CancelLocationPing();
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

    const bool bKey=IsInputKeyDown(EKeys::V);
    const bool bTrigger=IsInputKeyDown(EKeys::Gamepad_RightTrigger);
    int32 Finger=INDEX_NONE;
    for(int32 I=0;I<10;++I)
    {
        if(!TouchDown[I]||TouchRole[I]!=6) continue;
        if(Finger!=INDEX_NONE) bOtherAction=true;
        Finger=I;
    }
    const int32 Held=int32(bMouse)+int32(bKey)+int32(bTrigger)+int32(Finger!=INDEX_NONE);
    if(bWaitForRelease)
    {
        bWaitForRelease=Held!=0;
        return;
    }
    if(!Held&&PingSource==EPingSource::None) return;
    // An unbound controller axis or a popped modal cannot manufacture a
    // second gesture from the tail of a previous one.
    if(W<=0||H<=0||!IsLocalController()||!Hero.HasAuthority()||!GetWorld()||GetWorld()->IsPaused()||
       IsMoveInputIgnored()||IsLookInputIgnored()||Hero.Bands<=0||Hero.GetAttachParentActor()||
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
            PingSource=bRightStrip&&Cursor.Y>H-317?EPingSource::Button:EPingSource::Pointer;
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
            const float StickX=GetInputAnalogKeyState(EKeys::Gamepad_RightX);
            const float StickY=GetInputAnalogKeyState(EKeys::Gamepad_RightY);
            if(FMath::Abs(StickX)>.16f||FMath::Abs(StickY)>.16f)
                ApplyLook(StickX*Dt*740.f,StickY*Dt*550.f);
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
        if(Current==Phase::Orbit)
            ApplyLook(Cursor.X-PreviousCursor.X,Cursor.Y-PreviousCursor.Y);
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
            StretchFlightOwner=&Hero;
#if __has_include("../EBMStartMenu.h")
            UEBMStartMenu::AwaitLaunch(Hero);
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
    HUD.DrawRect(FLinearColor(.034f,.04f,.074f,.94f),W-98,H-316,94,48);
    HUD.DrawText(TEXT("Ping"),EBMStretchNative::Yellow(),W-90,H-301,
                 GEngine?GEngine->GetSmallFont():nullptr,1.15f);
    if(StretchOwner.Get()==Hero&&PingDriver.State()==EBMStretchTarget::Phase::Charging)
        EBMStretchNative::Draw(HUD,*this,PingDriver.Preview());
    else if(auto* Move=Cast<UEBMPingMovement>(Hero->GetCharacterMovement()))
        if(Move->InPing()) EBMStretchNative::Draw(HUD,*this,Move->Destination(),true);
}
