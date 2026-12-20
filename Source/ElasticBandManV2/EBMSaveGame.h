#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EBMSaveGame.generated.h"

class AEBMCharacter;

UCLASS()
class ELASTICBANDMANV2_API UEBMSaveGame : public USaveGame {
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Schema = 1;
    UPROPERTY(SaveGame) int64 Sequence = 0;
    UPROPERTY(SaveGame) TArray<int64> XP;
    UPROPERTY(SaveGame) TMap<FString,int32> Inventory;
    UPROPERTY(SaveGame) int32 Bands = 100;
    UPROPERTY(SaveGame) int32 Money = 0;
    UPROPERTY(SaveGame) int32 AdventureLoot = 0;
    UPROPERTY(SaveGame) int32 AdventureBundles = 0;
    UPROPERTY(SaveGame) float Special = 100.f;
    bool IsValidSnapshot() const;
    bool Matches(const UEBMSaveGame& Other) const;
};

namespace EBMLocalSave {
void Save(AEBMCharacter& Player);
void Load(AEBMCharacter& Player);
}
