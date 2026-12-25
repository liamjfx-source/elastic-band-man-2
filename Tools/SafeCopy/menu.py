"""Print no private source. Emit a local review patch for the joined start menu."""
from pathlib import Path
from difflib import unified_diff
from argparse import ArgumentParser


def once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise SystemExit(f"Menu drift at {anchor[:58]!r}. Keep the current host and review manually.")
    return text.replace(anchor, replacement, 1)


def after(text, anchor, body):
    return once(text, anchor, anchor + body)


def header(text):
    text = after(text, "Quit, Off, Stories", ", KeepCopy")
    text = after(text, "PackReady, Stories, StoryPick", ", ReviewBackup, CopyBackup")
    return after(text, "    EBMProfiles::FCard Active;", """
    int32 BackupSource = INDEX_NONE;
    double BackupReadyAt = 0.;""")


def actions(text):
    if '#include "HAL/PlatformTime.h"' not in text:
        text = after(text, '#include "EBMStartMenu.h"', '\n#include "HAL/PlatformTime.h"')
    text = after(text, "    case EPage::Colours: Display(ColourSource); break;", """
    case EPage::KeepCopy:
        BackupSource = INDEX_NONE;
        RefreshCards();
        Display(EPage::Slots);
        break;""")
    return after(text, "    case EAction::Slot: if (Page == EPage::Slots) SelectSlot(Value); break;", """
    case EAction::ReviewBackup:
        if (Page == EPage::Slots && !Active.Readable() && EBMProfiles::ValidNumber(Value) &&
            EBMProfiles::CanKeepBackup(Cards[Value]) && FirstFree() != INDEX_NONE)
        {
            BackupSource = Value;
            // A second mouse event from the same touch cannot approve a fork.
            BackupReadyAt = FPlatformTime::Seconds() + 0.4;
            Display(EPage::KeepCopy);
        }
        break;
    case EAction::CopyBackup:
        if (Page == EPage::KeepCopy && !Active.Readable() &&
            EBMProfiles::ValidNumber(BackupSource) && EBMProfiles::ValidNumber(Value) &&
            Value != BackupSource && Cards[Value].Empty() && FPlatformTime::Seconds() >= BackupReadyAt)
        {
            FString CopyNote;
            if (Bridge.Busy && Bridge.Busy(*Local, *Hero))
                CopyNote = TEXT("Wait until your activity is over.");
            else
                EBMProfiles::KeepBackup(*Hero, Cards[BackupSource], Cards[Value], CopyNote);
            BackupSource = INDEX_NONE;
            RefreshCards();
            Display(EPage::Slots, CopyNote);
        }
        break;""")


def view(text):
    spot = """                Paragraph(Detail, Mist, 3.f);
            }
        }
        Row(Button(TEXT("Back"), EAction::Back), 10.f);"""
    button = """
            if (!Active.Readable() && EBMProfiles::CanKeepBackup(Card))
            {
                if (FirstFree() != INDEX_NONE)
                    Row(Button(FString::Printf(TEXT("Keep a copy of %s"), *Card.DisplayName),
                        EAction::ReviewBackup, Card.Number), 6.f);
                else
                    Paragraph(TEXT("There is no empty space for a copy. You can still read this backup."), Sun);
            }"""
    text = once(text, spot, spot.replace("\n        }\n", button + "\n        }\n"))
    slots = """    case EPage::Slots:
        Heading(TEXT("LOCAL SAVES    /    01 - 03"), TEXT("All adventures"));"""
    return once(text, slots, """    case EPage::KeepCopy:
        Heading(TEXT("LOCAL SAVES    /    BACKUP"), TEXT("Keep a separate adventure?"));
        Row(Button(TEXT("Cancel"), EAction::Back, INDEX_NONE, true), 12.f);
        if (EBMProfiles::ValidNumber(BackupSource) && !Active.Readable() &&
            EBMProfiles::CanKeepBackup(Cards[BackupSource]))
        {
            const auto& BackupCard = Cards[BackupSource];
            Paragraph(FString::Printf(TEXT("Space %d    %s"), BackupSource + 1, *BackupCard.DisplayName), Ice);
            Paragraph(Summary(BackupCard), Mist);
            Paragraph(TEXT("Your last few changes might be missing. The original stays where it is."), Sun);
            Paragraph(TEXT("Your colours, items and story come along. Loose loot still needs to be secured."), Mist);
            for (const auto& Destination : Cards)
                if (Destination.Empty() && Destination.Number != BackupSource)
                    Row(Button(FString::Printf(TEXT("Copy to empty space %d"), Destination.Number + 1),
                        EAction::CopyBackup, Destination.Number), 8.f);
        }
        break;
""" + slots)


def main():
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("module", type=Path, help="Private Source/ElasticBandManV2 folder")
    cli.add_argument("patch", type=Path, help="Fresh .patch file outside the project")
    args = cli.parse_args()
    module = args.module.resolve(strict=True)
    target = args.patch.resolve()
    if target.suffix != ".patch" or module.parent.parent in target.parents:
        raise SystemExit("Choose a new .patch file outside the project.")
    changes = []
    for name, edit in (("EBMStartMenu.h", header), ("EBMStartMenu.cpp", actions),
                       ("EBMStartMenuView.cpp", view)):
        src = (module / name).resolve(strict=True)
        if src.parent != module:
            raise SystemExit("Use a private source copy without redirected files.")
        old = src.read_text(encoding="utf-8-sig")
        if any(key in old for key in ("KeepCopy", "BackupSource", "ReviewBackup", "CopyBackup")):
            raise SystemExit("SafeCopy menu already present or incompatible host.")
        new = edit(old)
        rel = "Source/ElasticBandManV2/" + name
        changes += unified_diff(old.splitlines(True), new.splitlines(True), "a/" + rel, "b/" + rel)
    with target.open("x", encoding="utf-8", newline="\n") as output:
        output.writelines(changes)


if __name__ == "__main__":
    main()
