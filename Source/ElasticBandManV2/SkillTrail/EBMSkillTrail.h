#pragma once

#include "CoreMinimal.h"

class AEBMCharacter;
enum class EEBMSkill : uint8;
namespace EBMBackpack { struct FPanel; }
namespace EBMWorkshop { struct FRecipe; }

// Read-only projections of the joined adventure. Selection only opens the
// existing page. Its current reach, confirmation and transaction rules apply.
namespace EBMSkillTrail
{
constexpr int32 First=1000;
enum class EPage : uint8 { Plan, Counter, Order };

struct FJump
{
    int32 Id=INDEX_NONE;
    FString Label;
    bool Valid() const {return Id>=First && !Label.IsEmpty();}
};
struct FGuide
{
    FString Lesson,Effect,Next;
    FJump Primary,Secondary;
};
struct FBatch
{
    bool bReady=false;
    int32 Units=0,Extra=0,XP=0;
    FString Missing;
};
struct FYield
{
    int32 Extra=0;
    int64 Remainder=0;
};

void Refresh(EBMBackpack::FPanel& Pack,const AEBMCharacter& Hero);
FGuide Inspect(const AEBMCharacter& Hero,const FString& Name);
FGuide Study(const AEBMCharacter& Hero,int32 Index,bool AxeEquipped);
FString Total(const AEBMCharacter& Hero);
FString Tools(const AEBMCharacter& Hero);
FString Ping(const AEBMCharacter& Hero);
bool Resolve(int32 Value,FString& Chapter,FString& Topic);

const TCHAR* Counter(EEBMSkill Skill);
int32 Rate(int32 Level);
FYield Accrue(int64 Before,int32 Points,int32 Count);
FBatch Preview(const AEBMCharacter& Hero,const EBMWorkshop::FRecipe& Plan,int32 Count);
FString Forecast(const AEBMCharacter& Hero,const EBMWorkshop::FRecipe& Plan,const FBatch& Batch);
}

