// EBMWorld.cpp file scope. The native menu header is already present.
#include "KitePost/EBMKitePost.h"

// AEBMCharacter::BeginPlay after Super, beside the existing Village install.
// Use exactly one call. Omit this if another join already calls Install.
UEBMKitePost::Install(*this);

// AEBMController::PlayerTick, below menu/modal handling and the #203
// passenger capture return, before ordinary world input. Keep any existing
// direct F service hit ahead. No key binding, second controller or extra tick.
if(WasInputKeyJustPressed(EKeys::F) && !bLeftHeld && !bZermattRailPanelHeld &&
   !IsMoveInputIgnored() && !IsLookInputIgnored() && UEBMStartMenu::OpenH01Shop(*this))
{
    CancelMiniMapTravel();
    bStreetInteractQueued=false;
    return;
}

// AEBMController::GamepadInteract, on the remaining proximity path after
// rail, direct hits and #203 Use. Preserve the original LT+Y ski chord.
if(!bLeftHeld && !bZermattRailPanelHeld && !IsMoveInputIgnored() &&
   !IsLookInputIgnored() && UEBMStartMenu::OpenH01Shop(*this)) return;

// Existing PadUse block immediately after GamepadInteract, alongside the
// passenger return. Consume the opening Y so it cannot trigger another action.
if(GetWorld()->IsPaused())
{
    CancelMiniMapTravel();
    bStreetInteractQueued=false;
    return;
}

