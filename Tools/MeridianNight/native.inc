// Native EBMWorld.cpp includes after the host declarations.
#include "MeridianNight/EBMNightRoute.h"
#include "MeridianTaxi/EBMSkyTaxi.h"

// AEBMCharacter::BeginPlay, after Super.
UEBMNightRoute::Install(*this);

// AEBMController::GamepadInteract. Use only as its final unhandled fallback,
// after real car, game object, marker, node and service resolution. The
// existing #114 PadUse action has already excluded LT+Y and busy services.
// 'Hero' is the original AEBMCharacter& parameter. No extra key poll.
if (!bMiniMapExpanded && !bKeyMarkerSettingsOpen && !Hero.bHeroPalettePicker &&
    !bLeftHeld && !bZermattRailPanelHeld && !RivercrestRider.IsValid() && !RivercrestCoasterRiding() &&
    !Hero.bWaitingAfterWorldFall && !StretchFlightOwner.IsValid() && !StretchOwner.IsValid() &&
    Hero.RoofPhase==AEBMCharacter::ERoofPhase::None && !EBMAlpineSkiGear::Mounted(Hero) &&
    !EBMIsRidgePassenger(Hero) && !EBMArcade::Active(*this) &&
    UEBMSkyTaxiService::Command(*this,ESkyCabAction::Call,true))
{
    if(UnifiedStretchEnabled()) CancelLocationPing();
    CancelMiniMapTravel();
    return;
}

