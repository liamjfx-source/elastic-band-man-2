#include "EBMBackpack.h"

#include "EBMWorld.h"

namespace EBMBackpack
{
FStock ReadStock(const AEBMCharacter& Player)
{
    FStock Stock;
    Stock.Safe = Player.Inventory.FindRef(TEXT("Healing bundle"));
    Stock.Loose = Player.AdventureBundles;
    Stock.Loot = Player.AdventureLoot;
    Stock.Wallet = Player.Money;
    Stock.CapacityLevel = Player.Level(EEBMSkill::Capacity);
    Stock.Health = Player.Bands;
    Stock.Maximum = Player.MaxBands();
    Stock.Bag = {Player.Inventory.FindRef(TEXT("Logs")), Player.Inventory.FindRef(TEXT("Timber")),
                 Player.Inventory.FindRef(TEXT("Scrap metal")), Player.Inventory.FindRef(TEXT("Basic axe")),
                 Stock.Loot > 0 || Stock.Loose > 0, Stock.Safe > 0 || Stock.Loose > 0};
    return Stock;
}

const TCHAR* SkillName(int32 Index)
{
    static const TCHAR* const Names[] = {TEXT("Elasticity"), TEXT("Band capacity"), TEXT("Gathering"),
        TEXT("Salvaging"), TEXT("Crafting"), TEXT("Construction")};
    static_assert(UE_ARRAY_COUNT(Names) == EBMProgression::SkillCount);
    return Index >= 0 && Index < EBMProgression::SkillCount ? Names[Index] : TEXT("Skill");
}

const TCHAR* HowToTrain(int32 Index)
{
    switch (static_cast<EEBMSkill>(Index))
    {
    case EEBMSkill::Elasticity: return TEXT("Land a ping to earn 4 XP per point of damage. A miss earns nothing.");
    case EEBMSkill::Capacity: return TEXT("Deal damage to earn XP. Each new level adds 10 to your maximum bands.");
    case EEBMSkill::Gathering: return TEXT("Gather logs or stone for 12 XP each. Equip the axe for faster wood gathering.");
    case EEBMSkill::Salvaging: return TEXT("Recover scrap metal for 12 XP per piece. Higher levels shorten the wait between pieces.");
    case EEBMSkill::Crafting: return TEXT("Mill logs for 10 XP each or craft an axe for 50 XP. The rating does not change Woodland recipes.");
    case EEBMSkill::Construction: return TEXT("For building and renovating. The Woodland workshop has no building jobs yet.");
    default: return TEXT("");
    }
}

FString Benefit(int32 Index, int32 Level)
{
    const int32 SafeLevel = EBMProgression::ClampLevel(Level);
    switch (static_cast<EEBMSkill>(Index))
    {
    case EEBMSkill::Elasticity:
        return FString::Printf(TEXT("Max hit %d   /   Range %.2f m"), EBMProgression::MaxHit(SafeLevel),
            EBMProgression::AttackRangeCm(SafeLevel) / 100.0);
    case EEBMSkill::Capacity:
        return FString::Printf(TEXT("%d maximum bands"), EBMProgression::MaxBands(SafeLevel));
    case EEBMSkill::Gathering:
    case EEBMSkill::Salvaging:
    {
        const auto Resource = Index == static_cast<int32>(EEBMSkill::Gathering) ?
            EBMAdventure::Work::Logs : EBMAdventure::Work::Scrap;
        return FString::Printf(TEXT("%.3f s between pickups by hand"),
            EBMAdventure::JobSeconds(Resource, SafeLevel, false));
    }
    case EEBMSkill::Crafting:
    case EEBMSkill::Construction:
        // A progression stat only. Never promise a faster station or free items.
        return FString::Printf(TEXT("Efficiency rating +%.1f%%"),
            EBMProgression::EfficiencyBonusBasisPoints(SafeLevel) / 100.0);
    default: return FString();
    }
}

FString PlanLine(const FStock& Stock, EPin Recipe)
{
    using EBMInventory::Outcome;
    const auto& Bag = Stock.Bag;
    if (Recipe == EPin::Timber)
    {
        const auto Result = Stock.Mill();
        if (Result.Status == Outcome::Success)
            return FString::Printf(TEXT("Sawmill   %d logs to %d timber"), Result.Processed, Result.Timber - Bag.Timber);
        return Result.Status == Outcome::MissingMaterials ? TEXT("Timber   Gather a log for the mill") :
            TEXT("Timber   Check your item counts");
    }
    if (Recipe != EPin::Axe) return FString();
    const auto Result = Stock.Bench();
    if (Result.Status == Outcome::Success) return TEXT("Axe ready   Use the workbench");
    if (Result.Status != Outcome::MissingMaterials) return TEXT("Axe   Check your item counts");
    if (Bag.Timber < 2 && Bag.Logs > 0) return TEXT("Axe   Take your logs to the sawmill");
    return FString::Printf(TEXT("Axe   Timber %d/2    Scrap %d/3"), FMath::Min(Bag.Timber, 2), FMath::Min(Bag.Scrap, 3));
}

const TCHAR* TabName(ETab Tab)
{
    switch (Tab)
    {
    case ETab::Items: return TEXT("Items");
    case ETab::Gear: return TEXT("Gear");
    case ETab::Recipes: return TEXT("Recipes");
    case ETab::Skills: return TEXT("Skills");
    case ETab::Loot: return TEXT("Loot");
    default: return TEXT("Backpack");
    }
}

const TCHAR* DrillName(EDrill Drill)
{
    switch (Drill)
    {
    case EDrill::Inspect: return TEXT("Inspect a carried item");
    case EDrill::Skill: return TEXT("Read an earned XP bar");
    case EDrill::Plan: return TEXT("Track the axe recipe");
    case EDrill::Ready: return TEXT("Ready your band ping");
    case EDrill::Compare: return TEXT("Compare loot at risk");
    default: return TEXT("Backpack practice");
    }
}

const TCHAR* DrillPrompt(EDrill Drill)
{
    switch (Drill)
    {
    case EDrill::Inspect: return TEXT("Items   Select a stack you carry to see how to use it.");
    case EDrill::Skill: return TEXT("Skills   Pick a skill with XP. Check what the next level adds.");
    case EDrill::Plan: return TEXT("Recipes   Track the basic axe to see what you still need.");
    case EDrill::Ready: return TEXT("Gear   Ready your band ping. Choose an enemy yourself to attack.");
    case EDrill::Compare: return TEXT("Loot   Compare the shop and hospital before you risk your haul.");
    default: return TEXT("");
    }
}
}
