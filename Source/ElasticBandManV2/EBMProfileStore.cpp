#include "EBMProfileStore.h"

#include "EBMSaveInternal.h"
#include "EBMWorld.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"

FString EBMProfiles::NormaliseDisplayName(const FString& Name, int32 Number)
{
    FString Result;
    for (TCHAR Ch : Name)
    {
        if (Result.Len() >= 18) break;
        if (FChar::IsAlnum(Ch) || Ch == TEXT('-') || Ch == TEXT('_') || Ch == TEXT(' ')) Result.AppendChar(Ch);
    }
    Result.TrimStartAndEndInline();
    return Result.IsEmpty() ? FString::Printf(TEXT("Player %d"), Number + 1) : Result;
}

bool UEBMProfileSave::ValidProfile() const
{
    return ProfileFormat == EBMProfiles::Format && Schema == EBMSaveRules::Version &&
        EBMProfiles::ValidNumber(ProfileNumber) && EBMProfiles::ValidColour(HeroPaletteIndex) &&
        (DisplayName.IsEmpty() || DisplayName == EBMProfiles::NormaliseDisplayName(DisplayName, ProfileNumber)) &&
        AdventureId.IsValid() && SavedUtcTicks > 0 && SavedUtcTicks <= FDateTime::MaxValue().GetTicks();
}

bool UEBMProfileSave::SameProfile(const UEBMProfileSave& Other) const
{
    return ProfileFormat == Other.ProfileFormat && ProfileNumber == Other.ProfileNumber &&
        AdventureId == Other.AdventureId && SavedUtcTicks == Other.SavedUtcTicks && DisplayName == Other.DisplayName && Matches(Other);
}

namespace EBMProfiles
{
namespace
{
using EBMSaveRules::Issue;
using EBMSaveRules::Status;
using EBMLocalSave::FHistory;

FString NameFor(int32 Number, int32 Side)
{
    return FString::Printf(TEXT("EBMV2_Adventure_%d_%s"), Number + 1, Side == 0 ? TEXT("A") : TEXT("B"));
}

struct FPair
{
    FHistory Files;
    FCard Card;
};

FPair Open(int32 Number)
{
    FPair Result;
    FCard& Card = Result.Card;
    if (!ValidNumber(Number)) return Result;
    Card.Number = Number;
    auto& Files = Result.Files;
    const UEBMProfileSave* Profiles[2] = {};
    for (int32 Side = 0; Side < 2; ++Side)
    {
        auto& Copy = Files.Copies[Side];
        Copy = EBMLocalSave::Read(*NameFor(Number, Side), false, true);
        if (!Copy.Data) continue;
        Profiles[Side] = CastChecked<UEBMProfileSave>(Copy.Data.Get());
        if (Profiles[Side]->ProfileNumber != Number)
        {
            Card.Issue = Issue::Conflict;
            return Result;
        }
    }

    // Slot one can continue a pre-menu adventure. Do not rename, update
    // or remove a single byte of the old files, even on first migration.
    if (Number == 0 && Files.Copies[0].Info.State == Status::Missing &&
        Files.Copies[1].Info.State == Status::Missing)
    {
        Files = EBMLocalSave::History();
        Card.bOlder = Files.Copies[0].Info.State != Status::Missing ||
                      Files.Copies[1].Info.State != Status::Missing;
    }
    else
    {
        const bool Both = Profiles[0] && Profiles[1];
        if (Both && (Profiles[0]->AdventureId != Profiles[1]->AdventureId ||
                     Profiles[0]->HeroPaletteIndex != Profiles[1]->HeroPaletteIndex))
        {
            Card.Issue = Issue::Conflict;
            return Result;
        }
        Files.Choice = EBMSaveRules::Select(Files.Copies[0].Info, Files.Copies[1].Info,
                                             Both && Profiles[0]->SameProfile(*Profiles[1]));
    }
    Card.Issue = Files.Choice.Problem;
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const auto& Copy = Files.Copies[Side];
        Card.Copies[Side] = {Copy.Info.State, Copy.Info.Sequence, Copy.PayloadCRC};
    }
    const int32 Best = Files.Choice.LoadIndex;
    if (Best < 0) return Result;
    const auto& Source = Files.Copies[Best];
    const auto& Progress = *Source.Data;
    Card.Colour = Progress.HeroPaletteIndex < 0 ? 0 : Progress.HeroPaletteIndex;
    Card.DisplayName = NormaliseDisplayName(Card.bOlder ? FString() : Profiles[Best]->DisplayName, Number);
    Card.Sequence = Progress.Sequence;
    Card.Pounds = Progress.Money;
    for (int64 XP : Progress.XP) Card.TotalLevel += EBMProgression::LevelForXp(XP);
    if (!Card.bOlder)
    {
        Card.SavedUtcTicks = Profiles[Best]->SavedUtcTicks;
        Card.AdventureId = Profiles[Best]->AdventureId;
    }
    return Result;
}

bool Refuse(FString& Error, const TCHAR* Message)
{
    Error = Message;
    return false;
}

bool Fresh(const AEBMCharacter& Player)
{
    if (Player.Money || Player.AdventureLoot || Player.AdventureBundles ||
        Player.Bands != Player.MaxBands() || Player.Special != 100.f ||
        Player.Inventory.Num() != 0 || Player.XP.Num() != EBMProgression::SkillCount)
        return false;
    for (int64 Value : Player.XP) if (Value != 0) return false;
    return true;
}

bool Store(AEBMCharacter& Player, FCard& Card, int32 Colour, const EBMLocalSave::FPreferences& Settings,
           bool bCreating, FString& Error, const FString& Name)
{
    Error.Reset();
    if (!ValidColour(Colour) || !Card.Writable() || (bCreating ? !Card.Empty() : !Card.Readable()))
        return Refuse(Error, TEXT("Choose an available adventure."));
    if (!AtRest(Player, bCreating, Error)) return false;
    if (bCreating && (!Fresh(Player) || Settings.bAxeEquipped || Settings.TutorialMilestones))
        return Refuse(Error, TEXT("New adventures need a fresh start at the tent. Your progress is safe."));

    const auto Current = Open(Card.Number);
    if (!Card.SameRevision(Current.Card) || Current.Files.Choice.WriteIndex < 0)
        return Refuse(Error, TEXT("This save has changed. Reopen the game before saving."));
    TStrongObjectPtr<UEBMProfileSave> Data(NewObject<UEBMProfileSave>());
    Data->Schema = EBMSaveRules::Version;
    Data->Sequence = Current.Files.Choice.NextSequence;
    Data->ProfileFormat = Format;
    Data->ProfileNumber = Card.Number;
    Data->DisplayName = NormaliseDisplayName(bCreating ? Name : Card.DisplayName, Card.Number);
    Data->HeroPaletteIndex = Colour;
    Data->AdventureId = Card.AdventureId.IsValid() ? Card.AdventureId : FGuid::NewGuid();
    Data->SavedUtcTicks = FDateTime::UtcNow().GetTicks();
    EBMLocalSave::Capture(*Data, Player, Settings);
    TArray<uint8> Bytes;
    if (!EBMSaveCodec::Encode(*Data, Bytes))
        return Refuse(Error, TEXT("This progress cannot be saved safely. Your files are unchanged."));

    const int32 Side = Card.bOlder ? 0 : Current.Files.Choice.WriteIndex;
    const FString Path = NameFor(Card.Number, Side);
    if (!UGameplayStatics::SaveDataToSlot(Bytes, Path, 0))
        return Refuse(Error, TEXT("Could not write the save. Check storage and keep the game open."));

    // Require the whole saved pair to resolve back to precisely what was sent.
    const auto ReadBack = Open(Card.Number);
    // A successful write must also leave the retained side alone. Migration
    // writes to a different pair, where the second side must still be empty.
    const auto Retained = Card.bOlder ? FCopyRevision{} : Card.Copies[1 - Side];
    if (ReadBack.Card.bOlder || ReadBack.Files.Choice.LoadIndex != Side ||
        !Retained.Matches(ReadBack.Card.Copies[1 - Side]) ||
        !ReadBack.Files.Copies[Side].Data ||
        !Data->SameProfile(*CastChecked<UEBMProfileSave>(ReadBack.Files.Copies[Side].Data.Get())))
        return Refuse(Error, TEXT("Could not verify the new copy. Keep the game open."));
    Card = ReadBack.Card;
    return true;
}
}

bool FCard::SameRevision(const FCard& Other) const
{
    return Number == Other.Number && Sequence == Other.Sequence && AdventureId == Other.AdventureId &&
        Copies[0].Matches(Other.Copies[0]) && Copies[1].Matches(Other.Copies[1]) &&
        Colour == Other.Colour && DisplayName == Other.DisplayName && Issue == Other.Issue && bOlder == Other.bOlder;
}

FCard Inspect(int32 Number) { return Open(Number).Card; }

FString Problem(const FCard& Card)
{
    switch (Card.Issue)
    {
    case EBMSaveRules::Issue::Conflict: return TEXT("Conflicting copies. Both are protected.");
    case EBMSaveRules::Issue::Unsupported: return TEXT("Needs a compatible game version.");
    case EBMSaveRules::Issue::Exhausted: return TEXT("Save limit reached. Read only.");
    case EBMSaveRules::Issue::Recovery:
        return Card.Readable() ? TEXT("Backup available. Read only.") : TEXT("Cannot read these files. Both are protected.");
    default: return FString();
    }
}

bool AtRest(AEBMCharacter& Player, bool bRequireCamp, FString& Error)
{
    Error.Reset();
    if (Player.GetAttachParentActor())
        return Refuse(Error, TEXT("Leave your ride and stand on the ground first."));
    for (const auto& Item : Player.Inventory)
        if (!EBMSaveRules::KnownItem(*Item.Key, Item.Key.Len()))
            return Refuse(Error, TEXT("This version cannot store all the items in your pack. Your files are unchanged."));
    if (EBMLocalSave::CheckPlayer(Player, bRequireCamp)) return true;
    Error = Player.Notice;
    if (Error.IsEmpty()) Error = TEXT("Stand still at camp and try again.");
    return false;
}

bool Create(AEBMCharacter& Player, FCard& Card, int32 Colour, const EBMLocalSave::FPreferences& Settings,
            FString& Error, const FString& DisplayName)
{
    return Store(Player, Card, Colour, Settings, true, Error, DisplayName);
}

bool Save(AEBMCharacter& Player, FCard& Card, const EBMLocalSave::FPreferences& Settings, FString& Error)
{
    return Store(Player, Card, Card.Colour, Settings, false, Error, FString());
}

bool Load(AEBMCharacter& Player, const FCard& Card, EBMLocalSave::FPreferences& Settings, FString& Error)
{
    Error.Reset();
    if (!Card.Readable()) return Refuse(Error, TEXT("Choose an existing adventure."));
    if (!AtRest(Player, true, Error)) return false;
    const auto Current = Open(Card.Number);
    const int32 Side = Current.Files.Choice.LoadIndex;
    if (Side < 0 || !Card.SameRevision(Current.Card))
        return Refuse(Error, TEXT("This save has changed. Review the adventure list again."));
    EBMLocalSave::Restore(Player, *Current.Files.Copies[Side].Data, Settings);
    return true;
}
}
