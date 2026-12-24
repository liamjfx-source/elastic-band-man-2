// Insert inside AEBMController::PlayerTick just after Super::PlayerTick.
// The staging tool preserves the rest of the private controller verbatim.
if (UEBMStartMenu::Enabled(GetWorld()))
{
    auto* MenuHero = Cast<AEBMCharacter>(GetPawn());
    if (!MenuHero) return;
    MenuHero->bHeroPalettePicker = false;
    static const FEBMMenuHooks MenuBridge = []
    {
        FEBMMenuHooks Hooks;
        Hooks.OtherUI = [](AEBMController& PC, AEBMCharacter&)
        {
            return PC.bMiniMapExpanded || PC.bKeyMarkerSettingsOpen || EBMArcade::Active(PC);
        };
        Hooks.Busy = [](AEBMController& PC, AEBMCharacter& Player)
        {
            return Player.bWaitingAfterWorldFall || EBMAlpineSkiGear::Mounted(Player) ||
                Player.RoofPhase != AEBMCharacter::ERoofPhase::None ||
                PC.StretchFlightOwner.IsValid() || PC.StretchOwner.IsValid() ||
                PC.RivercrestRider.IsValid() || PC.RivercrestCoasterRiding() ||
                Player.GetAttachParentActor() != nullptr;
        };
        Hooks.Read = [](AEBMController& PC, AEBMCharacter& Player, EBMLocalSave::FPreferences& State)
        {
            State = {Player.bStarterAxe, Player.StarterJournal.ForSave(),
                     Player.bStarterGuide, PC.CameraZoomGoal};
        };
        Hooks.Apply = [](AEBMController& PC, AEBMCharacter& Player,
                         const EBMLocalSave::FPreferences& State, int32 Colour)
        {
            Player.HeroPaletteIndex = Colour;
            Player.bHeroPalettePicker = false;
            Player.bStarterAxe = State.bAxeEquipped;
            Player.bStarterGuide = State.bTutorialEnabled;
            Player.StarterJournal.Restored(State.TutorialMilestones);
            PC.CameraZoomGoal = State.CameraZoom;
        };
        Hooks.Saved = [](AEBMCharacter& Player) { Player.StarterJournal.Saved(true); };
        Hooks.SetGuide = [](AEBMCharacter& Player, bool Visible) { Player.bStarterGuide = Visible; };
        return Hooks;
    }();
    if (UEBMStartMenu::Route(*this, *MenuHero, MenuBridge))
    {
        // Drop a press or drag that began before the modal took input.
        bLeftHeld = bLeftOrbit = bLeftUI = bStreetInteractQueued = false;
        WasMouse = WasSpace = bHeroPaletteTouchDown = false;
        return;
    }
}
