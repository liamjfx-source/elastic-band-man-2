#include "EBMStartMenu.h"

#include "EBMWoodlandGuide.h"
#include "EBMWorld.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
UEBMStartMenu* TutorialOwner(const AEBMCharacter& Player)
{
    auto* PC = Cast<AEBMController>(Player.GetController());
    return PC && PC->IsLocalController() && PC->GetPawn() == &Player ?
        PC->FindComponentByClass<UEBMStartMenu>() : nullptr;
}
}

bool UEBMStartMenu::HasTutorial(const AEBMCharacter& Player)
{
    const auto* Menu = TutorialOwner(Player);
    return Menu && Menu->Guide.IsValid() && Menu->Hero.Get() == &Player;
}

bool UEBMStartMenu::AwaitLaunch(AEBMCharacter& Player)
{
    auto* Menu = TutorialOwner(Player);
    if (!Menu || !Menu->Guide || Menu->Hero != &Player || !Menu->Bridge.ConfirmLaunch) return false;
    if (Menu->Page == EPage::Playing && !Player.GetAttachParentActor() && Player.Bands > 0)
        Menu->Guide->Launch.Arm(Player.GetWorld()->GetTimeSeconds(), Player.GetActorLocation().Z);
    return true;
}

void UEBMStartMenu::UpdateGuide(bool bForce)
{
    if (!Guide || !Bridge.Lessons || !IsValid(Hero) || !IsValid(Local)) return;
    EBMWoodlandGuide::FProgress Progress;
    if (!Bridge.Lessons(*Hero, Progress)) { Guide->View.bVisible = Guide->View.bTracking = false; return; }

    // The old screen and F5 are views of the same saved preference. Progress
    // keeps recording while hidden, with no popups or hint dismissal credits.
    bGuideVisible = Progress.bVisible;
    const bool Playing = Page == EPage::Playing && !UGameplayStatics::IsGamePaused(this);
    if (Playing && Guide->Launch.Until >= 0.0)
    {
        const auto* Move = Hero->GetCharacterMovement();
        if (Hero->GetAttachParentActor() || Hero->Bands <= 0 || Hero->bGrappling)
            Guide->Launch.Clear();
        else if (Move && Guide->Launch.Observe(GetWorld()->GetTimeSeconds(), Hero->GetActorLocation().Z,
                                             Hero->GetVelocity().Z, Move->IsFalling()) && Bridge.ConfirmLaunch)
        {
            Bridge.ConfirmLaunch(*Hero);
            Bridge.Lessons(*Hero, Progress);
        }
    }
    // A manually pinned recipe can stay visible independently of tutorial hints.
    const bool Show = Playing && Hero->Bands > 0 && !Hero->bGrappling &&
        !(Bridge.OtherUI && Bridge.OtherUI(*Local, *Hero)) && !(Bridge.Busy && Bridge.Busy(*Local, *Hero));
    Guide->Refresh(*Hero, Progress, Active, Show, bForce);
}

void UEBMStartMenu::Practise(int32 Hint)
{
    using EBMWoodlandGuide::EHint;
    if (!Guide || !Bridge.Lessons || !bOwnsPause || Page != EPage::Journal) return;
    UpdateGuide(true);
    const EHint Current = Guide->View.Goal.Hint;
    if (Hint != static_cast<int32>(Current) || (Current != EHint::Equip && Current != EHint::Heal) ||
        (Bridge.Busy && Bridge.Busy(*Local, *Hero)) || (Bridge.OtherUI && Bridge.OtherUI(*Local, *Hero)))
    {
        Display(EPage::Journal, TEXT("Finish your current action and check the guide again."));
        return;
    }
    if (Current == EHint::Equip && (!Bridge.ToggleAxe || Hero->Inventory.FindRef(TEXT("Basic axe")) < 1))
    {
        Display(EPage::Journal, TEXT("You need a basic axe in your pack."));
        return;
    }
    // Only resume on a deliberate action. Use the donor's behaviour in live
    // play so the journal cannot grant a free heal, equip or lesson on pause.
    if (!Leave()) { Display(EPage::Journal, TEXT("Resume to try this action.")); return; }
    if (Current == EHint::Equip)
    {
        if (!Bridge.ToggleAxe(*Hero)) Hero->Notify(TEXT("Your axe is unavailable."));
    }
    else
    {
        Hero->Heal();
    }
    Display(EPage::Playing);
}
