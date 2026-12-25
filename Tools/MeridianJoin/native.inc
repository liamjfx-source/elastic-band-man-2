// Placement fragments for the expanded private donor. Insert each once.

// 1. At file scope in EBMWorld.cpp and the native HUD translation unit.
#include "MeridianJoin/EBMCityVisit.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

// 2. AEBMCharacter::BeginPlay immediately after #123 UEBMNeighbours::Install.
EBMVisit::Install(*this);

// 3. EBMStartMenuBridge.inl. Add this as the first line of BOTH the
// Hooks.OtherUI and Hooks.Busy callbacks, whose controller parameter is PC.
// Keep the original checks in both. Apply the same predicate at any external
// instant save/load, warp, menu shortcut or purchase entry point.
if(EBMVisit::InTransit(PC)) return true;

// 4. AEBMController::PlayerTick after the single menu owner, in gameplay,
// before normal map, ski, world, stretch, touch and gamepad processing.
// Leave the donor's existing Meridian car driver route and guard intact.
{
    const auto* VisitClient=GetWorld()->GetGameViewport();
    const bool VisitFocus=VisitClient && VisitClient->Viewport && VisitClient->Viewport->HasFocus();
    const bool VisitFree=VisitFocus && !bLeftHeld && !bZermattRailPanelHeld &&
        !IsMoveInputIgnored() && !IsLookInputIgnored() && !GetWorld()->IsPaused();
    if(EBMVisit::Route(*this,VisitFree,Dt))
    {
        if(UnifiedStretchEnabled()) CancelLocationPing();
        CancelMiniMapTravel();
        bShowStretchMarker=false;
        bRoofHintReachable=false;
        WasMouse=IsInputKeyDown(EKeys::LeftMouseButton);
        WasRight=IsInputKeyDown(EKeys::RightMouseButton);
        WasSpace=IsInputKeyDown(EKeys::SpaceBar);
        return;
    }
}

// 5. AEBMController::GamepadInteract. Place only on the unhandled path
// after rail, aimed car, marker, actor, node and other real service hits.
// Leave the existing #114 PadUse selection and LT+Y ski chord in charge.
if(!bLeftHeld && !bZermattRailPanelHeld && EBMVisit::Use(*this,Hero)) return;

// 6. Back in the existing PadUse block, directly after the call to
// GamepadInteract and before checking EBMIsRidgePassenger(*P).
if(EBMVisit::InTransit(*this))
{
    if(UnifiedStretchEnabled()) CancelLocationPing();
    CancelMiniMapTravel();
    bShowStretchMarker=false;
    bRoofHintReachable=false;
    return;
}

// 7. AEBMHUD::DrawHUD after modal priority, before the on-foot HUD.
if(auto* VisitPC=GetOwningPlayerController())
{
    UEBMSkyTaxiService::Paint(*this,*VisitPC);
    if(UEBMSkyTaxiService::Busy(*VisitPC)) return;
}

