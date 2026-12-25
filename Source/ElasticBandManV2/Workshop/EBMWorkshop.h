#pragma once
#include "../Storybook/EBMStorybook.h"
#include "../EBMWorld.h"

namespace EBMWorkshop
{
constexpr const TCHAR* Page=TEXT("workshop");
constexpr const TCHAR* Lamp=TEXT("Field lantern");
constexpr const TCHAR* Magnet=TEXT("Salvage magnet");
constexpr const TCHAR* Sieve=TEXT("Stone sieve");
constexpr const TCHAR* Collar=TEXT("Filter collar");

// Price is per unit. Zero means the counter does not offer this direction.
struct FStock
{
    const TCHAR* Id;
    const TCHAR* Name;
    int32 Buy,Sell;
    const TCHAR* Help;
};
struct FNeed
{
    const TCHAR* Name=nullptr;
    int32 Units=0;
};
struct FRecipe
{
    const TCHAR* Id;
    const TCHAR* Output;
    int32 Amount;
    EEBMSkill Skill;
    int32 XP;
    FNeed Inputs[3];
};
struct FOrder
{
    const TCHAR* Id;
    EBMBook::EStation Place;
    const TCHAR* Client;
    const TCHAR* Line;
    FNeed Need;
    int32 Pay;
};

TConstArrayView<FStock> Stock();
TConstArrayView<FRecipe> Recipes();
TConstArrayView<FOrder> Orders();
const FStock* Product(const FString& Id);
const FRecipe* Recipe(const FString& Id);
const FOrder* Order(const FString& Id);
FString NameOf(EEBMSkill Skill);
FString Cost(const FRecipe& Plan,const AEBMCharacter& Hero);
FString Make(AEBMCharacter& Hero,const FRecipe& Plan,int32 Batches);
FString Trade(AEBMCharacter& Hero,const FStock& Good,int32 Units,bool Buy);
FString Deliver(AEBMCharacter& Hero,const FOrder& Job);
FString ToggleLight(AEBMCharacter& Hero);
bool Open(UWorld* World);
void RefreshLight(AEBMCharacter& Hero);
void Gathered(AEBMCharacter& Hero,const AEBMNode& Source);
float NextInterval(const AEBMCharacter& Hero,const AEBMNode* Target,float Previous);
int32 FilteredDamage(const AEBMCharacter& Hero,int32 Incoming);
}

