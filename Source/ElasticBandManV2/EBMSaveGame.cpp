#include "EBMSaveGame.h"
#include "EBMSaveInternal.h"
#include "EBMProfileStore.h"
#include "EBMWorld.h"
#include "EBMWoodlandGameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"

namespace EBMSaveCodec
{
static bool KnownKeys(const UEBMSaveGame& Snapshot)
{
    for (const auto& Pair : Snapshot.Inventory)
        if (!EBMSaveRules::KnownItem(*Pair.Key, Pair.Key.Len())) return false;
    return true;
}

static uint32 Checksum(const uint8* Payload, int32 Size)
{
    return FCrc::MemCrc32(Payload, Size);
}

bool Encode(UEBMSaveGame& Snapshot, TArray<uint8>& Bytes)
{
    Bytes.Reset();
    if (Snapshot.Schema != EBMSaveRules::Version || !Snapshot.IsValidSnapshot()) return false;
    if (const auto* Profile = Cast<UEBMProfileSave>(&Snapshot))
        if (!Profile->ValidProfile()) return false;
    TArray<uint8> Payload;
    if (!UGameplayStatics::SaveGameToMemory(&Snapshot, Payload) || Payload.IsEmpty() ||
        Payload.Num() > MAX_int32 - EBMSaveRules::HeaderSize) return false;
    Bytes.AddUninitialized(EBMSaveRules::HeaderSize);
    EBMSaveRules::WriteHeader(Bytes.GetData(), static_cast<uint32>(Payload.Num()),
                              Checksum(Payload.GetData(), Payload.Num()));
    Bytes.Append(Payload);
    return true;
}

FRead Decode(TArray<uint8> Bytes, bool bLegacy, bool bProfile)
{
    FRead Result;
    using EBMSaveRules::Status;
    if (bProfile && bLegacy) { Result.Info.State = Status::Unsupported; return Result; }
    int32 Expected = EBMSaveRules::LegacyVersion;
    if (!bLegacy)
    {
        Result.Info.State = EBMSaveRules::Inspect(Bytes.GetData(), Bytes.Num(), Checksum);
        if (Result.Info.State != Status::Valid) return Result;
        Expected = static_cast<int32>(EBMSaveRules::Get32(Bytes.GetData() + 4));
        Bytes.RemoveAt(0, EBMSaveRules::HeaderSize, EAllowShrinking::No);
    }
    // Original PR #10 used unframed UE save archives. Restrict the importer to
    // the expected UE header, class and schema, and never write those slots.
    Result.Info.State = Status::Damaged;
    if (Bytes.Num() <= 4 || FMemory::Memcmp(Bytes.GetData(), "GVAS", 4) != 0) return Result;
    USaveGame* Raw = UGameplayStatics::LoadGameFromMemory(Bytes);
    if (!Raw) return Result;
    Result.Info.State = Status::Unsupported;
    if (Raw->GetClass() != (bProfile ? UEBMProfileSave::StaticClass() : UEBMSaveGame::StaticClass()))
        return Result;
    if (bProfile && CastChecked<UEBMProfileSave>(Raw)->ProfileFormat != EBMProfiles::Format)
        return Result;
    auto* Snapshot = CastChecked<UEBMSaveGame>(Raw);
    if (Snapshot->Schema != Expected || !KnownKeys(*Snapshot)) return Result;
    Result.Info.State = Status::Damaged;
    if (!Snapshot->IsValidSnapshot() || (bProfile && !CastChecked<UEBMProfileSave>(Snapshot)->ValidProfile()))
        return Result;
    Result.PayloadCRC = Checksum(Bytes.GetData(), Bytes.Num());
    Result.Info = {Status::Valid, Snapshot->Sequence};
    Result.Data.Reset(Snapshot);
    return Result;
}
}

bool UEBMSaveGame::IsValidSnapshot() const
{
    if (XP.Num() != EBMProgression::SkillCount || HeroPaletteIndex < -1 ||
        HeroPaletteIndex >= EBMProfiles::Colours) return false;
    EBMProgression::Xp Values[EBMProgression::SkillCount]{};
    for (int32 Index = 0; Index < XP.Num(); ++Index) Values[Index] = XP[Index];
    if (!EBMSaveRules::ValidFields(Schema, Sequence, Values, XP.Num(), Bands, Money,
                                   AdventureLoot, AdventureBundles, Special)) return false;
    if (!EBMSaveCodec::KnownKeys(*this)) return false;
    for (const auto& Pair : Inventory) if (Pair.Value <= 0) return false;
    const EBMSkiEquipment::Kit SkiGear{Inventory.FindRef(TEXT("Rental ski kit")), Inventory.FindRef(TEXT("Owned ski kit"))};
    if (!SkiGear.Valid()) return false;
    if (Schema == EBMSaveRules::LegacyVersion)
        return !bAxeEquipped && TutorialMilestones == 0 && bTutorialEnabled && CameraZoom == 480.f;
    return EBMSaveRules::ValidPreferences(bAxeEquipped, Inventory.FindRef(TEXT("Basic axe")),
                                           TutorialMilestones, CameraZoom, Schema);
}

bool UEBMSaveGame::Matches(const UEBMSaveGame& Other) const
{
    if (Schema != Other.Schema || Sequence != Other.Sequence || XP != Other.XP ||
        Bands != Other.Bands || Money != Other.Money || AdventureLoot != Other.AdventureLoot ||
        AdventureBundles != Other.AdventureBundles || Special != Other.Special ||
        bAxeEquipped != Other.bAxeEquipped || TutorialMilestones != Other.TutorialMilestones ||
        bTutorialEnabled != Other.bTutorialEnabled || CameraZoom != Other.CameraZoom ||
        HeroPaletteIndex != Other.HeroPaletteIndex || Inventory.Num() != Other.Inventory.Num()) return false;
    for (const auto& Pair : Inventory)
        if (Other.Inventory.FindRef(Pair.Key) != Pair.Value) return false;
    return true;
}

namespace EBMLocalSave
{
using EBMSaveRules::Issue;
using EBMSaveRules::Status;
static constexpr int32 UserIndex = 0;
// Keep the framed pair names: earlier v2 readers refuse a v3 envelope instead of silently loading stale progress.
static const TCHAR* const Slots[] = {TEXT("EBMV2_Woodland_Local_v2_A"), TEXT("EBMV2_Woodland_Local_v2_B")};
static const TCHAR* const LegacySlots[] = {TEXT("EBMV2_Woodland_Local_A"), TEXT("EBMV2_Woodland_Local_B")};

FRead Read(const TCHAR* SlotName, bool bLegacy, bool bProfile)
{
    FRead Result;
    if (!UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex)) return Result;
    TArray<uint8> Bytes;
    if (UGameplayStatics::LoadDataFromSlot(Bytes, SlotName, UserIndex))
        return EBMSaveCodec::Decode(MoveTemp(Bytes), bLegacy, bProfile);
    Result.Info.State = Status::Unreadable;
    return Result;
}

FHistory History()
{
    FHistory Result;
    auto& A = Result.Copies[0];
    auto& B = Result.Copies[1];
    A = Read(Slots[0], false);
    B = Read(Slots[1], false);
    if (A.Info.State == Status::Missing && B.Info.State == Status::Missing)
    {
        Result.bLegacy = true;
        A = Read(LegacySlots[0], true);
        B = Read(LegacySlots[1], true);
    }
    const bool bIdentical = A.Data && B.Data && A.Data->Matches(*B.Data);
    Result.Choice = EBMSaveRules::Select(A.Info, B.Info, bIdentical);
    return Result;
}

bool CheckPlayer(AEBMCharacter& Player, bool bLoading)
{
    UWorld* World = Player.GetWorld();
    if (!World) return false;
    if (World->GetNetMode() != NM_Standalone || !Player.HasAuthority() ||
        !Player.IsLocallyControlled() || World->GetNumPlayerControllers() != 1 ||
        !World->GetAuthGameMode<AEBMWoodlandGameMode>())
    {
        Player.Notify(TEXT("Local progress requires a single-player Woodland game"));
        return false;
    }
    const auto* Movement = Player.GetCharacterMovement();
    if (Player.Bands <= 0 || !Player.Aggro.IsEmpty() || IsValid(Player.Target.Get()) ||
        Player.PendingSpecial.IsValid() || Player.bGrappling || Player.bCharging ||
        !Movement || !Movement->IsMovingOnGround() || !(Player.GetVelocity().SizeSquared() < 100.0))
    {
        Player.Notify(TEXT("Stop moving and finish your action outside combat first"));
        return false;
    }
    // A game mode can still exist after binding failed. Require the runtime
    // tent and the tagged start, without hard-coding a map name or coordinates.
    bool bBound = false;
    for (TActorIterator<AEBMNode> It(World); It; ++It)
        if (It->Kind == EEBMKind::Tent && It->ActorHasTag(TEXT("EBM_BOUND=station.tent")))
        {
            bBound = true;
            break;
        }
    const APlayerStart* Start = nullptr;
    for (TActorIterator<APlayerStart> It(World); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("EBM_WOODLAND_013C")) ||
            !It->ActorHasTag(TEXT("EBM_ID=player.start"))) continue;
        if (Start) { Start = nullptr; break; }
        Start = *It;
    }
    if (!bBound || !Start)
    {
        Player.Notify(TEXT("The campsite is unavailable. Your progress files are unchanged"));
        return false;
    }
    if (bLoading && !(FVector::Dist(Player.GetActorLocation(), Start->GetActorLocation()) <= 300.0))
    {
        Player.Notify(TEXT("Return to the campsite starting point to load"));
        return false;
    }
    return true;
}

static bool Refuse(AEBMCharacter& Player, Issue Problem)
{
    switch (Problem)
    {
    case Issue::Unsupported: Player.Notify(TEXT("Incompatible save. Use the matching game version")); break;
    case Issue::Conflict: Player.Notify(TEXT("Conflicting saves. Both copies preserved")); break;
    case Issue::Recovery: Player.Notify(TEXT("A save needs recovery. Existing files preserved")); break;
    case Issue::Exhausted: Player.Notify(TEXT("Save sequence exhausted. Existing files preserved")); break;
    default: Player.Notify(TEXT("No local save found")); break;
    }
    return false;
}

void Capture(UEBMSaveGame& Data, const AEBMCharacter& Player, const FPreferences& State)
{
    Data.XP = Player.XP;
    Data.Inventory = Player.Inventory;
    Data.Bands = Player.Bands;
    Data.Money = Player.Money;
    Data.AdventureLoot = Player.AdventureLoot;
    Data.AdventureBundles = Player.AdventureBundles;
    Data.Special = Player.Special;
    Data.bAxeEquipped = State.bAxeEquipped;
    Data.TutorialMilestones = State.TutorialMilestones;
    Data.bTutorialEnabled = State.bTutorialEnabled;
    Data.CameraZoom = State.CameraZoom;
}

void Restore(AEBMCharacter& Player, const UEBMSaveGame& Data, FPreferences& OutState)
{
    // No mutation before the complete snapshot has passed validation.
    Player.XP = Data.XP;
    Player.Inventory = Data.Inventory;
    Player.Bands = Data.Bands;
    Player.Money = Data.Money;
    Player.AdventureLoot = Data.AdventureLoot;
    Player.AdventureBundles = Data.AdventureBundles;
    Player.Special = Data.Special;
    Player.Target = nullptr;
    Player.PendingSpecial.Reset();
    Player.Mode = TEXT("Move");
    Player.bRunning = false;
    Player.Charge = 0;
    Player.Anchor = FVector::ZeroVector;
    Player.NextAction = 0;
    Player.NextCombatAt = Player.GetWorld()->GetTimeSeconds() + 1.0;
    Player.GetCharacterMovement()->StopMovementImmediately();
    OutState = {Data.bAxeEquipped, Data.TutorialMilestones, Data.bTutorialEnabled, Data.CameraZoom};
}

bool HasSave()
{
    return History().Choice.LoadIndex >= 0;
}

bool Save(AEBMCharacter& Player, const FPreferences& State)
{
    if (!CheckPlayer(Player, false)) return false;
    const FHistory Current = History();
    if (Current.Choice.WriteIndex < 0) return Refuse(Player, Current.Choice.Problem);
    TStrongObjectPtr<UEBMSaveGame> Data(NewObject<UEBMSaveGame>());
    Data->Schema = EBMSaveRules::Version;
    Data->Sequence = Current.Choice.NextSequence;
    Capture(*Data, Player, State);
    TArray<uint8> Bytes;
    if (!EBMSaveCodec::Encode(*Data, Bytes))
    {
        Player.Notify(TEXT("Could not validate your progress. Existing files preserved"));
        return false;
    }
    const int32 Dest = Current.bLegacy ? 0 : Current.Choice.WriteIndex;
    if (!UGameplayStatics::SaveDataToSlot(Bytes, Slots[Dest], UserIndex))
    {
        Player.Notify(TEXT("Save failed. Check your available storage"));
        return false;
    }
    const FRead Check = Read(Slots[Dest], false);
    if (!Check.Data || !Data->Matches(*Check.Data))
    {
        Player.Notify(TEXT("Save verification failed. Keep your game open"));
        return false;
    }
    Player.Notify(TEXT("Progress saved and verified"));
    return true;
}

bool Load(AEBMCharacter& Player, FPreferences& OutState)
{
    if (!CheckPlayer(Player, true)) return false;
    const FHistory Current = History();
    if (Current.Choice.LoadIndex < 0) return Refuse(Player, Current.Choice.Problem);
    const auto& Data = *Current.Copies[Current.Choice.LoadIndex].Data;

    Restore(Player, Data, OutState);
    if (Current.Choice.Problem == Issue::Recovery)
        Player.Notify(TEXT("Backup loaded. Repair the other copy before saving"));
    else if (Data.Schema != EBMSaveRules::Version)
        Player.Notify(TEXT("Earlier progress loaded. Save to upgrade your progress"));
    else
        Player.Notify(TEXT("Progress loaded. Unsecured loot remains at risk"));
    return true;
}
}
