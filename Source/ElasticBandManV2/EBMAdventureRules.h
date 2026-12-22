#pragma once

#include "EBMInventory.h"
#include "EBMProgression.h"
#include "EBMSaveRules.h"
#include <cstdint>

// The journal listens to successful play, never button presses or hint dismissal.
// The bit positions are part of the v2 save format. Append, never reorder.
namespace EBMAdventure
{
enum class Lesson : std::uint8_t
{
    Move, Launch, Log, Scrap, Timber, Craft, Equip, Hit, Defeat, Secure, Heal,
    Save, Reload, Count
};
using Flags = std::uint32_t;

constexpr Flags Bit(Lesson Value)
{
    return Value < Lesson::Count ? (Flags{1} << static_cast<unsigned>(Value)) : 0u;
}

inline constexpr Flags BeforeSave = Bit(Lesson::Save) - 1u;
inline constexpr Flags BeforeReload = BeforeSave | Bit(Lesson::Save);
inline constexpr Flags All = BeforeReload | Bit(Lesson::Reload);
static_assert((All & ~EBMSaveRules::TutorialMask) == 0);

struct Journal
{
    Flags Earned = 0;

    constexpr bool Has(Lesson Value) const { return (Earned & Bit(Value)) != 0u; }
    constexpr void Record(Lesson Value)
    {
        if (Value < Lesson::Save) Earned |= Bit(Value);
    }
    constexpr int Completed() const
    {
        int Total = 0;
        for (Flags Bits = Earned & All; Bits; Bits &= Bits - 1u) ++Total;
        return Total;
    }
    // Include the prospective flag in the serialized data. Commit to live state
    // only after Save has written AND read back the same payload.
    constexpr Flags ForSave() const
    {
        return (Earned & BeforeSave) == BeforeSave ? Earned | Bit(Lesson::Save) : Earned;
    }
    constexpr void Saved(bool Verified)
    {
        if (Verified) Earned = ForSave();
    }
    constexpr void Restored(Flags FromDisk)
    {
        Earned = FromDisk;
        if ((Earned & BeforeReload) == BeforeReload) Earned |= Bit(Lesson::Reload);
        else Earned &= ~(Bit(Lesson::Save) | Bit(Lesson::Reload));
    }
};

struct Supplies
{
    int Logs = 0;
    int Timber = 0;
    int Scrap = 0;
    int Axes = 0;
    bool AtRisk = false;
    bool CanUseBundle = false;
};

// Unordered play is intentional. Reacquire lost loot, never require an extra
// recipe just because the player finished a later lesson first.
constexpr Lesson Next(const Journal& Book, const Supplies& Bag)
{
    if (!Book.Has(Lesson::Move)) return Lesson::Move;
    if (!Book.Has(Lesson::Launch)) return Lesson::Launch;
    if (!Book.Has(Lesson::Log)) return Lesson::Log;
    if (!Book.Has(Lesson::Scrap)) return Lesson::Scrap;
    if (!Book.Has(Lesson::Timber)) return Bag.Logs > 0 ? Lesson::Timber : Lesson::Log;
    if (!Book.Has(Lesson::Craft) || (!Book.Has(Lesson::Equip) && Bag.Axes <= 0))
    {
        if (Bag.Timber < 2) return Bag.Logs > 0 ? Lesson::Timber : Lesson::Log;
        if (Bag.Scrap < 3) return Lesson::Scrap;
        return Lesson::Craft;
    }
    if (!Book.Has(Lesson::Equip)) return Lesson::Equip;
    if (!Book.Has(Lesson::Hit)) return Lesson::Hit;
    if (!Book.Has(Lesson::Defeat)) return Lesson::Defeat;
    if (!Book.Has(Lesson::Heal) && Bag.CanUseBundle) return Lesson::Heal;
    if (!Book.Has(Lesson::Secure)) return Bag.AtRisk ? Lesson::Secure : Lesson::Defeat;
    if (!Book.Has(Lesson::Heal)) return Lesson::Heal;
    if (!Book.Has(Lesson::Save)) return Lesson::Save;
    if (!Book.Has(Lesson::Reload)) return Lesson::Reload;
    return Lesson::Count;
}

constexpr bool ToggleAxe(int Owned, bool& Equipped)
{
    if (Owned < 1)
    {
        Equipped = false;
        return false;
    }
    Equipped = !Equipped;
    return true;
}

enum class Work { Logs, Stone, Scrap, Saw, Bench, Construction };

constexpr double JobSeconds(Work Task, int SkillLevel, bool AxeEquipped)
{
    const double Base = Task == Work::Bench ? 1.5 : Task == Work::Saw ? 1.25 :
        Task == Work::Construction ? 2.0 : 1.0;
    const double Skill = EBMProgression::EfficiencyBonusBasisPoints(SkillLevel) / 10000.0;
    // The tool's benefit grows with Gathering. It never bypasses materials.
    const double Tool = Task == Work::Logs && AxeEquipped ? 0.5 + 0.5 * Skill : 0.0;
    return Base / (1.0 + Skill + Tool);
}

struct SkillBar
{
    int Level;
    EBMProgression::Xp Current, Span, ToNext;
};

constexpr SkillBar Progress(EBMProgression::Xp XP)
{
    using namespace EBMProgression;
    XP = ClampXp(XP);
    const int Level = LevelForXp(XP);
    if (Level == MaxLevel) return {Level, 1, 1, 0};
    const Xp Start = RequiredXp(Level);
    const Xp End = RequiredXp(Level + 1);
    return {Level, XP - Start, End - Start, End - XP};
}

// Portable policy used by a single timed job per character. Repeated clicks,
// moving out of range and an interrupted work animation never spend materials.
struct Job
{
    double ReadyAt = 0.0;
    double Duration = 0.0;
    constexpr bool Active() const { return Duration > 0.0; }
    constexpr void Cancel() { *this = {}; }
    constexpr void Start(double Now, Work Task, int Level, bool Equipped)
    {
        Duration = JobSeconds(Task, Level, Equipped);
        ReadyAt = Now + Duration;
    }
    constexpr double Fraction(double Now) const
    {
        if (!Active() || Now <= ReadyAt - Duration) return 0.0;
        return Now >= ReadyAt ? 1.0 : 1.0 - (ReadyAt - Now) / Duration;
    }
    constexpr bool Finish(double Now, bool StillValid)
    {
        if (!StillValid) Cancel();
        if (!Active() || !(Now >= ReadyAt)) return false;
        Cancel();
        return true;
    }
};
}
