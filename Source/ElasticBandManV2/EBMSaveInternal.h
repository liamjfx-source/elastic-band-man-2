#pragma once

#include "EBMSaveCodec.h"

// Shared internals of the legacy and profile adapters. Only a validated
// read is allowed to replace live fields. Neither adapter spawns a world.
namespace EBMLocalSave
{
using EBMSaveCodec::FRead;

struct FHistory
{
    FRead Copies[2];
    EBMSaveRules::Selection Choice;
    bool bLegacy = false;
};

FRead Read(const TCHAR* SlotName, bool bLegacy, bool bProfile = false);
FHistory History();
bool CheckPlayer(AEBMCharacter& Player, bool bLoading);
void Capture(UEBMSaveGame& Data, const AEBMCharacter& Player, const FPreferences& State);
void Restore(AEBMCharacter& Player, const UEBMSaveGame& Data, FPreferences& OutState);
}
