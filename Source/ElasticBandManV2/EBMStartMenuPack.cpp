#include "EBMStartMenu.h"

#include "EBMWoodlandGuide.h"
#include "EBMWorld.h"

void UEBMStartMenu::OpenBackpack(int32 TabIndex)
{
    using namespace EBMBackpack;
    if (!Guide || !Active.Readable() || (Page != EPage::Playing && !bOwnsPause)) return;
    if (Page != EPage::Playing && Page != EPage::Pause && Page != EPage::Journal && Page != EPage::Drills && Page != EPage::Checklist) return;
    if (Page == EPage::Playing && (!CanPause() || (Bridge.Busy && Bridge.Busy(*Local, *Hero)))) return;
    PackSource = Page;
    Pack = FPanel{};
    if (TabIndex >= 0 && TabIndex < TabCount) Pack.Tab = static_cast<ETab>(TabIndex);
    else if (bGuideVisible)
    {
        const auto Hint = Guide->View.Goal.Hint;
        if (Hint == EBMWoodlandGuide::EHint::Heal || Hint == EBMWoodlandGuide::EHint::Equip)
            Pack.Tab = ETab::Gear;
        else Pack.Tab = TabFor(Guide->View.Practice);
    }
    // Stable keys bind a click to the displayed stack even if the bag changes.
    // Six rows is a page size, never an inventory limit.
    for (const auto& Pair : Hero->Inventory) if (Pair.Value > 0) Pack.Keys.Add(Pair.Key);
    Pack.Keys.Sort();
    if (Page == EPage::Playing) Open(EPage::Backpack);
    else Display(EPage::Backpack);
}

void UEBMStartMenu::PackAction(EAction Action, int32 Value)
{
    using namespace EBMBackpack;
    if (!Guide || !bOwnsPause || Page != EPage::Backpack || !Active.Readable()) return;
    UpdateGuide(true);
    const auto Stock = ReadStock(*Hero);
    auto& Training = Guide->Training;
    const auto Previous = Training.Earned;
    FString Feedback;
    switch (Action)
    {
    case EAction::PackTab:
        if (Value < 0 || Value >= TabCount) return;
        Pack.Tab = static_cast<ETab>(Value);
        break;
    case EAction::PackPage:
        if (Pack.Tab != ETab::Items || !Pack.Keys.IsValidIndex(Value) || Value % PageSize != 0) return;
        Pack.Offset = Value;
        Pack.Selected.Reset();
        break;
    case EAction::PackItem:
        if (Pack.Tab != ETab::Items || !Pack.Keys.IsValidIndex(Value) ||
            Value < Pack.Offset || Value - Pack.Offset >= PageSize) return;
        Pack.Selected = Pack.Keys[Value];
        if (Hero->Inventory.FindRef(Pack.Selected) <= 0)
        {
            Pack.Selected.Reset();
            Feedback = TEXT("This stack is no longer in your pack.");
        }
        else Training.Inspect(Hero->Inventory.FindRef(Pack.Selected));
        break;
    case EAction::PackSkill:
        if (Pack.Tab != ETab::Skills || !Hero->XP.IsValidIndex(Value) || Value >= EBMProgression::SkillCount) return;
        Pack.Skill = Value;
        Training.Study(Hero->XP[Value]);
        if (bGuideVisible && !Training.Has(EDrill::Skill)) Feedback = TEXT("Try a skill with XP to complete this exercise.");
        break;
    case EAction::PackPin:
        if (Pack.Tab != ETab::Recipes || Value < 0 || Value > static_cast<int32>(EPin::Axe)) return;
        Training.Pin(static_cast<EPin>(Value), Stock.Bag);
        Feedback = Training.Tracking == EPin::None ? TEXT("Recipe unpinned.") :
            TEXT("Recipe pinned. Resume to see the materials you need.");
        break;
    case EAction::PackCompare:
        if (Pack.Tab != ETab::Loot) return;
        Pack.bCompare = !Pack.bCompare;
        if (Pack.bCompare)
        {
            Training.Compare(Stock.Bag.AtRisk, Guide->View.Book.Has(EBMAdventure::Lesson::Secure));
            if (bGuideVisible && !Training.Has(EDrill::Compare))
                Feedback = TEXT("Try again with loot from an enemy.");
        }
        break;

    case EAction::PackReady:
    case EAction::PackAxe:
    case EAction::PackHeal:
    {
        // Never open a combat target, spend a bundle or change a tool just
        // because the player visited an exercise. Recheck after the click.
        if (Pack.Tab != ETab::Gear) return;
        if (Hero->Bands <= 0 || !Hero->HasAuthority() ||
            (Bridge.Busy && Bridge.Busy(*Local, *Hero)) ||
            (Bridge.OtherUI && Bridge.OtherUI(*Local, *Hero)))
        {
            Feedback = TEXT("Finish your current activity first.");
            break;
        }
        if (Action == EAction::PackAxe && (!Bridge.ToggleAxe || Stock.Bag.Axes < 1 ||
            Guide->View.bAxeEquipped == (Value != 0)))
        {
            Feedback = TEXT("Check your axe before changing gear.");
            break;
        }
        if (Action == EAction::PackHeal && !Stock.Heal().Success)
        {
            Feedback = Stock.Health >= Stock.Maximum ? TEXT("Your bands are full.") : TEXT("You need a bundle.");
            break;
        }
        if (Action == EAction::PackReady && (IsValid(Hero->Target.Get()) || Hero->PendingSpecial.IsValid()))
        {
            Feedback = TEXT("Finish your current action first.");
            break;
        }
        if (!Leave()) { Feedback = TEXT("Still paused. No action taken."); break; }
        if (Action == EAction::PackAxe)
        {
            if (!Bridge.ToggleAxe(*Hero)) Hero->Notify(TEXT("Your axe is unavailable."));
        }
        else if (Action == EAction::PackHeal) Hero->Heal();
        else
        {
            // The same stance selected by the native combat control. A ping
            // still needs a target, range, line of sight and a successful hit.
            Local->SetMode(3);
            const bool Armed = Hero->Mode == TEXT("Combat");
            Training.Ready(Armed);
            Hero->Notify(Armed ? TEXT("Band ping ready. Select an enemy to attack.") :
                                 TEXT("Combat mode unavailable."));
        }
        Display(EPage::Playing);
        return;
    }
    default: return;
    }
    const auto NewBits = Training.Earned & ~Previous;
    for (int32 I = 0; I < DrillCount; ++I)
    {
        const auto Drill = static_cast<EDrill>(I);
        if (bGuideVisible && (NewBits & Flag(Drill)))
            Feedback = FString::Printf(TEXT("Done   %s    /    %d of %d"), DrillName(Drill), Training.Completed(), DrillCount);
    }
    Display(EPage::Backpack, Feedback);
}
