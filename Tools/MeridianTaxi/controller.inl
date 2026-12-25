// Include ONCE in the expanded #103 AEBMController::PlayerTick, after the
// single top menu route and before normal world input. bTaxiHostFree is the
// donor's on-foot admission, excluding the taxi itself. See DOT.md.
{
    auto* TaxiHero=Cast<AEBMCharacter>(GetPawn());
    const bool bTaxiAvailable=bTaxiHostFree && TaxiHero &&
        !bMiniMapExpanded && !bKeyMarkerSettingsOpen && !TaxiHero->bHeroPalettePicker &&
        !bLeftHeld && !bZermattRailPanelHeld &&
        !RivercrestRider.IsValid() && !RivercrestCoasterRiding() &&
        !StretchFlightOwner.IsValid() && !StretchOwner.IsValid() &&
        TaxiHero->RoofPhase==AEBMCharacter::ERoofPhase::None &&
        !EBMAlpineSkiGear::Mounted(*TaxiHero) && !EBMIsRidgePassenger(*TaxiHero);
    if(UEBMSkyTaxiService::Route(*this,bTaxiAvailable,Dt))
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

