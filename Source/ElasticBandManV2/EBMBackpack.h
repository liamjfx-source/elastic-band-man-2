#pragma once

#include "CoreMinimal.h"
#include "EBMBackpackRules.h"

class AEBMCharacter;

namespace EBMBackpack
{
struct FPanel
{
    ETab Tab = ETab::Items;
    TArray<FString> Keys;
    FString Selected;
    int32 Offset = 0;
    int32 Skill = INDEX_NONE;
    bool bCompare = false;
};

FStock ReadStock(const AEBMCharacter& Player);
const TCHAR* SkillName(int32 Index);
const TCHAR* HowToTrain(int32 Index);
FString Benefit(int32 Index, int32 Level);
FString PlanLine(const FStock& Stock, EPin Recipe);
const TCHAR* DrillName(EDrill Drill);
const TCHAR* DrillPrompt(EDrill Drill);
const TCHAR* TabName(ETab Tab);
}
