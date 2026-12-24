#pragma once

#include "CoreMinimal.h"
#include "EBMSaveGame.h"
#include "EBMSaveRules.h"
#include "UObject/StrongObjectPtrTemplates.h"

// Kept separate from the disk adapter so automation tests never touch a player's slots.
namespace EBMSaveCodec
{
struct FRead
{
    EBMSaveRules::Slot Info;
    uint32 PayloadCRC = 0;
    TStrongObjectPtr<UEBMSaveGame> Data{nullptr};
};

bool Encode(UEBMSaveGame& Snapshot, TArray<uint8>& Bytes);
FRead Decode(TArray<uint8> Bytes, bool bLegacy, bool bProfile = false);
}
