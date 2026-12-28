// Replace only the Space && !WasSpace charge pair after the existing
// right-grip release in AEBMController::PlayerTick. Keep both WasSpace
// assignments in the existing branches. Same local names as #114.
const bool bOnSkis=EBMAlpineSkiGear::Mounted(*P);
const bool bSpringFree=EBMWallSpring::FSpring::Enabled() && !bOnSkis && !Right && !PadUse && !PadSki && !PadStretch &&
    !bKeyMarkerSettingsOpen && !bMiniMapExpanded && !bPlayerSkillsOpen &&
    !bPlayerInventoryOpen && !P->bWaitingAfterWorldFall && !P->bHeroPalettePicker &&
    P->RoofPhase==AEBMCharacter::ERoofPhase::None && !StretchOwner.IsValid() &&
    !StretchFlightOwner.IsValid() && !EBMIsRidgePassenger(*P) &&
    !RivercrestRider.IsValid() && !RivercrestCoasterRiding() &&
    !WasInputKeyJustPressed(EKeys::Escape) && !IsInputKeyDown(EKeys::E) &&
    !IsInputKeyDown(EKeys::F) && !IsInputKeyDown(EKeys::Q) &&
    !(bGTA && (PadAttack || PadPower || PadHeal || PadPack || PadBack));
const bool bJumpEdge=Space && !WasSpace;
const bool bWallPress=P->WallSpring.Update(*P,bJumpEdge,bSpringFree);
if(!bOnSkis)
{
    if(bJumpEdge && !bWallPress) P->bCharging=true;
    if(!Space && WasSpace) P->ReleaseJump();
}

