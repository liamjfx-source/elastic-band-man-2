#pragma once

#include "../EBMWorld.h"
#include "../Meridian/EBMMeridianCity.h"
#include "../MeridianTaxi/EBMSkyTaxi.h"
#include "../MeridianNight/EBMNightRoute.h"
#include "../KitePost/EBMKitePost.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

// Include in the expanded Windows world and HUD only after the joined donor
// files have been staged. No new player component or second controller tick.
namespace EBMVisit
{
inline void Install(AEBMCharacter& H)
{
    UEBMNightRoute::Install(H);
    UEBMKitePost::Install(H);
}

inline bool InTransit(const APlayerController& PC)
{
    return UEBMSkyTaxiService::Busy(PC) || AEBMMeridianCar::Drives(PC);
}

// The controller has already offered the press to direct world hits and
// services with higher priority. The city provides the proximity fallback.
inline bool Use(APlayerController& PC,AEBMCharacter& H)
{
    if(PC.GetPawn()!=&H || !PC.IsLocalController() || InTransit(PC) ||
       H.bCharging || H.bGrappling || H.Swing.Active() ||
       !AEBMController::CanFreeSwing(H)) return false;
    if(AEBMMeridianCity::UseNearby(H,PC)) return true;
    return UEBMSkyTaxiService::Command(PC,ESkyCabAction::Call,true);
}

// The chooser needs an on-foot pawn. A passenger must retain camera,
// Skip and Return while intentionally attached and hidden.
inline bool Route(APlayerController& PC,bool Allowed,float Dt)
{
    const bool Keyboard=PC.WasInputKeyJustPressed(EKeys::F);
    if(!Keyboard && !UEBMSkyTaxiService::Running(PC)) return false;
    auto* H=Cast<AEBMCharacter>(PC.GetPawn());
    const bool MayStart=Allowed && H && !H->bCharging && !H->bGrappling &&
        !H->Swing.Active() && AEBMController::CanFreeSwing(*H);
    if(UEBMSkyTaxiService::Route(PC,MayStart,Dt)) return true;
    return MayStart && Keyboard && Use(PC,*H);
}
}

