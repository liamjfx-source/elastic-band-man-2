// Native EBMWorld.cpp only. Replace the StartGrab definition shown in
// #114 gta_layout.patch after the full declarations, including #103's
// StretchTargeting/EBMPingMovement.h. Add the Swing member as in the
// reference header hunk. Use this same gate for Update and Release.
bool AEBMController::CanFreeSwing(AEBMCharacter& H)
{
    auto* P=Cast<AEBMController>(H.GetController());
    auto* M=Cast<UEBMPingMovement>(H.GetCharacterMovement());
    return P && M && P->GetPawn()==&H && !M->InPing() &&
        H.RoofPhase==AEBMCharacter::ERoofPhase::None && !H.bWaitingAfterWorldFall &&
        !H.bHeroPalettePicker && !P->bMiniMapExpanded && !P->bKeyMarkerSettingsOpen &&
        !P->StretchOwner.IsValid() && !P->StretchFlightOwner.IsValid() &&
        !EBMAlpineSkiGear::Mounted(H) && !EBMIsRidgePassenger(H);
}
void AEBMController::StartGrab(float X,float Y)
{
    auto* P=Cast<AEBMCharacter>(GetPawn());
    if(!P || P->Swing.Active()) return;
    FHitResult Hit;
    const bool Pick=TraceGrabSurface(X,Y,Hit);
    if(Pick && P->TryRoofGrip(Hit)) return;
    if(EBMSwing::FWeb::Enabled())
    {
        FVector Eye,Direction;
        if(!DeprojectScreenPositionToWorld(X,Y,Eye,Direction)) return;
        P->Swing.Press(*P,Pick?&Hit:nullptr,Direction,CanFreeSwing(*P));
        return;
    }
    if(Pick) P->BeginGrapple(Hit.ImpactPoint);
}

