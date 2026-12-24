#pragma once

#include "EBMAdventureRules.h"
#include "EBMRecovery.h"

// These are deliberate, optional practice actions in the backpack. The
// original journal still owns all world actions, save and reload eligibility.
namespace EBMBackpack
{
using EBMAdventure::Flags;
using EBMAdventure::Lesson;

enum class ETab : std::uint8_t { Items, Gear, Recipes, Skills, Loot, Count };
enum class EDrill : std::uint8_t { Inspect, Skill, Plan, Ready, Compare, Count };
enum class EPin : std::uint8_t { None, Timber, Axe };
inline constexpr int PageSize = 6;
inline constexpr int DrillCount = static_cast<int>(EDrill::Count);
inline constexpr int TabCount = static_cast<int>(ETab::Count);
inline constexpr Flags First = Flags{1} << 13;
inline constexpr Flags Mask = ((Flags{1} << DrillCount) - 1u) * First;
static_assert((Mask & EBMAdventure::All) == 0 && (Mask & ~EBMSaveRules::TutorialMask) == 0);

constexpr Flags Flag(EDrill Drill)
{
    return Drill < EDrill::Count ? First << static_cast<unsigned>(Drill) : 0u;
}

constexpr ETab TabFor(EDrill Drill)
{
    switch (Drill)
    {
    case EDrill::Skill: return ETab::Skills;
    case EDrill::Plan: return ETab::Recipes;
    case EDrill::Ready: return ETab::Gear;
    case EDrill::Compare: return ETab::Loot;
    default: return ETab::Items;
    }
}

struct FTraining
{
    Flags Earned = 0;
    Flags Stored = 0;
    EPin Tracking = EPin::None;
    int Before = 0;

    constexpr bool Has(EDrill Drill) const { return (Earned & Flag(Drill)) != 0; }
    constexpr bool Dirty() const { return Stored != Earned; }
    constexpr int Completed() const
    {
        int Count = 0;
        for (Flags Bits = Earned & Mask; Bits; Bits &= Bits - 1u) ++Count;
        return Count;
    }
    constexpr void Restore(Flags Data)
    {
        Earned = Stored = Data & Mask;
        Tracking = EPin::None;
        Before = 0;
    }
    constexpr Flags ForSave(Flags Original) const { return (Original & ~Mask) | Earned; }
    constexpr void Saved() { Stored = Earned; }
    constexpr void Inspect(int Quantity)
    {
        if (Quantity > 0) Earned |= Flag(EDrill::Inspect);
    }
    constexpr void Study(EBMProgression::Xp Xp)
    {
        if (Xp > 0 && Xp <= EBMProgression::MaxXp) Earned |= Flag(EDrill::Skill);
    }
    constexpr void Pin(EPin PinType, const EBMAdventure::Supplies& Bag)
    {
        Tracking = PinType;
        Before = PinType == EPin::Timber ? Bag.Timber : Bag.Axes;
        if (PinType == EPin::Axe) Earned |= Flag(EDrill::Plan);
    }
    constexpr void Observe(const EBMAdventure::Supplies& Bag)
    {
        if ((Tracking == EPin::Timber && Bag.Timber > Before) ||
            (Tracking == EPin::Axe && Bag.Axes > Before))
            Tracking = EPin::None;
    }
    constexpr void Ready(bool CombatMode)
    {
        if (CombatMode) Earned |= Flag(EDrill::Ready);
    }
    constexpr void Compare(bool HasLooseLoot, bool SecuredAtShop)
    {
        if (HasLooseLoot || SecuredAtShop) Earned |= Flag(EDrill::Compare);
    }

    // Only offer a drill when it can be done. Do not force a second sale,
    // kill, recipe or level-up on a player who acted ahead of the hints.
    constexpr EDrill Suggest(const EBMAdventure::Journal& Journal, bool HasItems, bool HasXP,
                             bool AtRisk, bool InCombat, bool HealNow) const
    {
        if (InCombat || HealNow) return EDrill::Count;
        if (AtRisk && !Has(EDrill::Compare)) return EDrill::Compare;
        if (HasItems && !Has(EDrill::Inspect)) return EDrill::Inspect;
        if (HasXP && !Has(EDrill::Skill)) return EDrill::Skill;
        if ((Journal.Has(Lesson::Log) || Journal.Has(Lesson::Scrap) || Journal.Has(Lesson::Craft)) &&
            !Has(EDrill::Plan)) return EDrill::Plan;
        if ((Journal.Has(Lesson::Equip) || Journal.Has(Lesson::Hit)) && !Has(EDrill::Ready))
            return EDrill::Ready;
        if (Journal.Has(Lesson::Secure) && !Has(EDrill::Compare)) return EDrill::Compare;
        return EDrill::Count;
    }
};

// The world remains the only authority for spending, awarding and healing.
// These queries reuse its arithmetic, including capacity and overflow checks.
struct FStock
{
    EBMAdventure::Supplies Bag;
    int Health = 0, Maximum = 0;
    int Wallet = 0, Loot = 0, Safe = 0, Loose = 0;
    int CapacityLevel = 1;

    constexpr EBMInventory::SawmillResult Mill() const
    {
        return EBMInventory::ProcessLogs(Bag.Logs, Bag.Timber);
    }
    constexpr EBMInventory::AxeResult Bench() const
    {
        return EBMInventory::CraftAxe(Bag.Timber, Bag.Scrap, Bag.Axes);
    }
    constexpr EBMRecovery::HealResult Heal() const
    {
        return EBMRecovery::Heal(Health, Maximum, Safe, Loose);
    }
    constexpr EBMRecovery::SecureResult Shop() const
    {
        return EBMRecovery::Secure(Wallet, Loot, Safe, Loose);
    }
    constexpr EBMRecovery::DeathResult Hospital() const
    {
        return EBMRecovery::OnDeath(Wallet, Loot, Loose, CapacityLevel);
    }
};
}
