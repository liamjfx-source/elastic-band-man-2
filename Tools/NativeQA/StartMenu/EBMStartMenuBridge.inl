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
        Hooks.Busy = [](AEBMController& PC, AEBMCharacter& MenuPlayer)
        {
            return MenuPlayer.bWaitingAfterWorldFall || EBMAlpineSkiGear::Mounted(MenuPlayer) ||
                MenuPlayer.RoofPhase != AEBMCharacter::ERoofPhase::None ||
                PC.StretchFlightOwner.IsValid() || PC.StretchOwner.IsValid() ||
                PC.RivercrestRider.IsValid() || PC.RivercrestCoasterRiding() ||
                MenuPlayer.GetAttachParentActor() != nullptr;
        };
        Hooks.Read = [](AEBMController& PC, AEBMCharacter& MenuPlayer, EBMLocalSave::FPreferences& State)
        {
            State = {MenuPlayer.bStarterAxe, MenuPlayer.StarterJournal.ForSave(),
                     MenuPlayer.bStarterGuide, PC.CameraZoomGoal};
        };
        Hooks.Apply = [](AEBMController& PC, AEBMCharacter& MenuPlayer,
                         const EBMLocalSave::FPreferences& State, int32 Colour)
        {
            MenuPlayer.HeroPaletteIndex = Colour;
            MenuPlayer.bHeroPalettePicker = false;
            MenuPlayer.bStarterAxe = State.bAxeEquipped;
            MenuPlayer.bStarterGuide = State.bTutorialEnabled;
            MenuPlayer.StarterJournal.Restored(State.TutorialMilestones);
            PC.CameraZoomGoal = State.CameraZoom;
        };
        Hooks.Saved = [](AEBMCharacter& MenuPlayer) { MenuPlayer.StarterJournal.Saved(true); };
        Hooks.SetGuide = [](AEBMCharacter& MenuPlayer, bool Visible) { MenuPlayer.bStarterGuide = Visible; };
        Hooks.Lessons = [](AEBMCharacter& MenuPlayer, EBMWoodlandGuide::FProgress& Progress)
        {
            if (!MenuPlayer.AdventureEnabled()) return false;
            Progress = {MenuPlayer.StarterJournal.Earned, MenuPlayer.bStarterGuide, MenuPlayer.bStarterAxe};
            return true;
        };
        Hooks.ConfirmLaunch = [](AEBMCharacter& MenuPlayer)
        {
            MenuPlayer.StarterJournal.Record(EBMAdventure::Lesson::Launch);
        };
        Hooks.ToggleAxe = [](AEBMCharacter& MenuPlayer)
        {
            if (!EBMAdventure::ToggleAxe(MenuPlayer.Inventory.FindRef(TEXT("Basic axe")), MenuPlayer.bStarterAxe))
                return false;
            if (MenuPlayer.bStarterAxe) MenuPlayer.RecordStarter(EBMAdventure::Lesson::Equip);
            MenuPlayer.Notify(MenuPlayer.bStarterAxe ? TEXT("Basic axe equipped") : TEXT("Basic axe unequipped"));
            return true;
        };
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
