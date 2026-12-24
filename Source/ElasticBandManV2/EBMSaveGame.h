#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EBMSaveGame.generated.h"

class AEBMCharacter;

// Keep the reflected class and PR #10 field names to read the original pair.
UCLASS()
class ELASTICBANDMANV2_API UEBMSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame) int32 Schema = 1;
    UPROPERTY(SaveGame) int64 Sequence = 0;
    UPROPERTY(SaveGame) TArray<int64> XP;
    UPROPERTY(SaveGame) TMap<FString, int32> Inventory;
    UPROPERTY(SaveGame) int32 Bands = 100;
    UPROPERTY(SaveGame) int32 Money = 0;
    UPROPERTY(SaveGame) int32 AdventureLoot = 0;
    UPROPERTY(SaveGame) int32 AdventureBundles = 0;
    UPROPERTY(SaveGame) float Special = 100.f;
    UPROPERTY(SaveGame) bool bAxeEquipped = false;
    UPROPERTY(SaveGame) uint32 TutorialMilestones = 0;
    UPROPERTY(SaveGame) bool bTutorialEnabled = true;
    UPROPERTY(SaveGame) float CameraZoom = 480.f;
    // The private Classic Coil donor already uses this reflected name.
    // -1 means a pre-colour snapshot. Never persist a global picker here.
    UPROPERTY(SaveGame) int32 HeroPaletteIndex = -1;

    bool IsValidSnapshot() const;
    bool Matches(const UEBMSaveGame& Other) const;
};

namespace EBMLocalSave
{
struct FPreferences
{
    bool bAxeEquipped = false;
    uint32 TutorialMilestones = 0;
    bool bTutorialEnabled = true;
    float CameraZoom = 480.f;
};

// Synchronous. Query HasSave on opening the menu rather than during rendering.
ELASTICBANDMANV2_API bool HasSave();
ELASTICBANDMANV2_API bool Save(AEBMCharacter& Player, const FPreferences& State);
ELASTICBANDMANV2_API bool Load(AEBMCharacter& Player, FPreferences& OutState);
}
