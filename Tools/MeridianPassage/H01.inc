// H01 passenger-only hooks in the private H01 donor. No second menu route.
// Include this header once at file scope in EBMWorld.cpp and the actual HUD TU.
#include "MeridianPassage/H01Passage.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

// EBMStartMenuBridge.inl. Insert as the first line of BOTH Hooks.OtherUI
// and Hooks.Busy. Keep every existing busy check after it. Use the identical
// predicate to veto external save, load, restart, warp and trade shortcuts.
if(EBMPassage::Captured(PC)) return true;

// AEBMController::PlayerTick just after the existing start menu route and
// higher-priority modal returns. Before map, world presses, ski and stretch.
{
    auto* PassageClient=GetWorld()->GetGameViewport();
    const bool FocusedOnGame=PassageClient && PassageClient->Viewport &&
        PassageClient->Viewport->HasFocus();
    const bool MayOffer=FocusedOnGame && !bLeftHeld && !bZermattRailPanelHeld &&
        !IsMoveInputIgnored() && !IsLookInputIgnored() && !GetWorld()->IsPaused();
    if(EBMPassage::Route(*this,MayOffer,Dt))
    {
        if(UnifiedStretchEnabled()) CancelLocationPing();
        CancelMiniMapTravel();
        bShowStretchMarker=false;
        bRoofHintReachable=false;
        bStreetInteractQueued=false;
        WasMouse=IsInputKeyDown(EKeys::LeftMouseButton);
        WasRight=IsInputKeyDown(EKeys::RightMouseButton);
        WasSpace=IsInputKeyDown(EKeys::SpaceBar);
        return;
    }
}

// AEBMController::GamepadInteract, unhandled proximity fallback only. Keep
// #114's LT+Y and all actual direct interaction targets ahead of this line.
if(!bLeftHeld && !bZermattRailPanelHeld && EBMPassage::Use(*this,Hero)) return;

// Existing PadUse block immediately after GamepadInteract, before the
// EBMIsRidgePassenger check. Do not issue another call or bind a new input.
if(EBMPassage::Captured(*this))
{
    if(UnifiedStretchEnabled()) CancelLocationPing();
    CancelMiniMapTravel();
    bShowStretchMarker=false;
    bRoofHintReachable=false;
    bStreetInteractQueued=false;
    return;
}

// AEBMHUD::DrawHUD, after existing modal returns and before on-foot HUD.
if(auto* PassagePC=GetOwningPlayerController())
{
    UEBMSkyTaxiService::Paint(*this,*PassagePC);
    if(UEBMSkyTaxiService::Busy(*PassagePC)) return;
}

