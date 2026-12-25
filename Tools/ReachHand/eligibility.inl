// In native EBMWorld.cpp after the #103 movement, ski and ride headers.
// Declare public static bool CanReach(AEBMCharacter& H); on AEBMController.
bool AEBMController::CanReach(AEBMCharacter& H)
{
    auto* C=Cast<AEBMController>(H.GetController());
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    if(!EBMReach::FHand::Enabled() || !C || C->GetPawn()!=&H || !M ||
       M->InPing() || !M->IsMovingOnGround()) return false;
    if(H.Target && !H.Target->bDepleted && H.Target->HP>0) return false;
    if(H.BandShot.At>=0. && H.GetWorld()->GetTimeSeconds()-H.BandShot.At<.54) return false;
    return !H.bHeroPalettePicker && !H.bWaitingAfterWorldFall && !H.GetAttachParentActor() &&
        H.RoofPhase==AEBMCharacter::ERoofPhase::None && !C->bMiniMapExpanded &&
        !C->bKeyMarkerSettingsOpen && !C->bPlayerSkillsOpen && !C->bPlayerInventoryOpen &&
        !C->StretchOwner.IsValid() && !C->StretchFlightOwner.IsValid() &&
        !C->RivercrestRider.IsValid() && !C->RivercrestCoasterRiding() &&
        !EBMAlpineSkiGear::Mounted(H) && !EBMIsRidgePassenger(H);
}

