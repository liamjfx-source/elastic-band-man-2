// Native EBMWorld.cpp after the existing ski/ride headers and
// StretchTargeting/EBMPingMovement.h. Declare both functions public static
// on AEBMController. No dependency on #120, #126 or #127 is mandatory.
bool AEBMController::MayRoll(AEBMCharacter& H)
{
    auto* C=Cast<AEBMController>(H.GetController());
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    if(!C || C->GetPawn()!=&H || !M || M->InPing() || !UnifiedStretchEnabled() ||
       FParse::Param(FCommandLine::Get(),TEXT("EBMNoStretchPose")) ||
       !H.GetMesh() || !H.GetMesh()->GetSkeletalMeshAsset() ||
       H.GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton().GetNum()!=47) return false;
    if(H.Target && !H.Target->bDepleted && H.Target->HP>0) return false;
    if(H.BandShot.At>=0. && H.GetWorld()->GetTimeSeconds()-H.BandShot.At<.54) return false;
    return !H.bHeroPalettePicker && !H.bWaitingAfterWorldFall && !H.GetAttachParentActor() &&
        H.RoofPhase==AEBMCharacter::ERoofPhase::None && !C->bMiniMapExpanded &&
        !C->bKeyMarkerSettingsOpen && !C->bPlayerSkillsOpen && !C->bPlayerInventoryOpen &&
        !C->StretchOwner.IsValid() && !C->StretchFlightOwner.IsValid() &&
        !C->RivercrestRider.IsValid() && !C->RivercrestCoasterRiding() &&
        !EBMAlpineSkiGear::Mounted(H) && !EBMIsRidgePassenger(H);
}

bool AEBMController::StandForAction(AEBMCharacter& H)
{
    if(!H.CoilRoll.Busy()) return true;
    if(H.CoilRoll.Leave(H)) return true;
    H.Notify(TEXT("Roll into the open before standing up."));
    return false;
}

// The next two snippets belong at separate sites in the existing PlayerTick.
//
// A. After ordinary AddMovementInput, outside the direction condition, on
// EVERY on-foot frame, including no movement. Use the same Run level as
// native walk speed. With #127 also require !P->ReachHand.Active().
if(EBMCoilRoll::FRoll::Enabled())
{
    const bool bFreeRoll=MayRoll(*P) && !Space && !Right && !Mouse &&
        !PadGrapple && !PadUse && !PadSki && !PadStretch &&
        !(bGTA && (PadAttack || PadPower || PadHeal || PadPack || PadBack));
    P->CoilRoll.Step(*P,Run || P->bRunning,bFreeRoll);
}

// B. Wrap the OLD jump charge edge only. Keep its release. With #126 add
// !P->CoilRoll.Busy() to bSpringFree and keep !bWallPress on the last line.
if(Space && !WasSpace && StandForAction(*P)) P->bCharging=true;

