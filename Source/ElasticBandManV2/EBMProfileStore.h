#pragma once

#include "CoreMinimal.h"
#include "EBMSaveGame.h"
#include "EBMSaveRules.h"
#include "EBMProfileStore.generated.h"

// The v3 player payload stays compatible with the existing two-slot reader.
// New profiles have a distinct reflected class and their own slot names.
UCLASS()
class ELASTICBANDMANV2_API UEBMProfileSave final : public UEBMSaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 ProfileFormat = 0;
    UPROPERTY(SaveGame) int32 ProfileNumber = INDEX_NONE;
    UPROPERTY(SaveGame) FGuid AdventureId;
    UPROPERTY(SaveGame) int64 SavedUtcTicks = 0;
    UPROPERTY(SaveGame) FString DisplayName;

    bool ValidProfile() const;
    bool SameProfile(const UEBMProfileSave& Other) const;
};

namespace EBMProfiles
{
constexpr int32 Count = 3;
constexpr int32 Colours = 6;
constexpr int32 Format = 1;
constexpr bool ValidNumber(int32 Number) { return Number >= 0 && Number < Count; }
constexpr bool ValidColour(int32 Colour) { return Colour >= 0 && Colour < Colours; }
FString NormaliseDisplayName(const FString& Name, int32 Number);

struct FCopyRevision
{
    EBMSaveRules::Status State = EBMSaveRules::Status::Missing;
    int64 Sequence = 0;
    uint32 PayloadCRC = 0;
    bool Matches(const FCopyRevision& Other) const
    {
        return State == Other.State && Sequence == Other.Sequence && PayloadCRC == Other.PayloadCRC;
    }
};

// A menu choice is bound to what the player saw. Re-read the pair before
// committing an action. A new session must never adopt another slot's files.
struct FCard
{
    int32 Number = INDEX_NONE;
    int32 Colour = INDEX_NONE;
    int32 Pounds = 0;
    int32 TotalLevel = 0;
    int64 Sequence = 0;
    int64 SavedUtcTicks = 0;
    FGuid AdventureId;
    FString DisplayName;
    EBMSaveRules::Issue Issue = EBMSaveRules::Issue::None;
    bool bOlder = false;
    FCopyRevision Copies[2];
    bool Empty() const { return ValidNumber(Number) && Sequence == 0 && Issue == EBMSaveRules::Issue::None; }
    bool Readable() const { return ValidNumber(Number) && Sequence > 0; }
    bool Writable() const { return ValidNumber(Number) && Issue == EBMSaveRules::Issue::None; }
    bool SameRevision(const FCard& Other) const;
};

FCard Inspect(int32 Number);
FString Problem(const FCard& Card);
bool AtRest(AEBMCharacter& Player, bool bRequireCamp, FString& Error);
bool Create(AEBMCharacter& Player, FCard& Card, int32 Colour, const EBMLocalSave::FPreferences& Settings,
            FString& Error, const FString& DisplayName = FString());
bool Save(AEBMCharacter& Player, FCard& Card, const EBMLocalSave::FPreferences& Settings, FString& Error);
bool Load(AEBMCharacter& Player, const FCard& Card, EBMLocalSave::FPreferences& Settings, FString& Error);
}
