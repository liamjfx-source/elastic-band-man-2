#pragma once

#include "EBMAdventureRules.h"

// The save-format journal is authoritative. The suggested route is transient:
// looking at a page, arriving at a marker and owning an item award nothing.
namespace EBMWoodlandGuide
{
using EBMAdventure::Lesson;

enum class EDestination : std::uint8_t
{
    None, FallenLog, Scrap, Sawmill, Bench, Experiment, Shop, Camp
};

enum class EHint : std::uint8_t
{
    Walk, Launch, GatherLog, GatherScrap, Process, Craft, Equip,
    FirstHit, Defeat, FightAgain, Escape, Sell, Heal, KeepBundle,
    ReadOnly, UnsupportedPack, Settle, Save, ReturnToCamp, Reload, Finished
};

struct FProgress
{
    // Use Journal::Earned, never ForSave(), which includes a prospective save.
    EBMAdventure::Flags Earned = 0;
    bool bVisible = false;
    bool bAxeEquipped = false;
};

struct FSituation
{
    EBMAdventure::Journal Book;
    EBMAdventure::Supplies Bag;
    bool bHurt = false;
    bool bInCombat = false;
    bool bFighting = false;
    bool bWritable = true;
    bool bSupportedPack = true;
    bool bAtCamp = false;
    bool bAtRest = false;
};

struct FGoal
{
    Lesson Step;
    EHint Hint;
    EDestination Destination = EDestination::None;
};

constexpr FGoal NextGoal(const FSituation& State)
{
    using D = EDestination;
    using H = EHint;
    const auto& Book = State.Book;
    const auto& Bag = State.Bag;

    if ((Book.Earned & EBMAdventure::All) == EBMAdventure::All)
        return {Lesson::Count, H::Finished};

    // An encounter can begin before any lesson. Never steer a pursued player
    // towards a shop whose transaction will refuse them.
    if (!Book.Has(Lesson::Heal) && Bag.CanUseBundle && State.bHurt)
        return {Lesson::Heal, H::Heal};
    if (State.bInCombat || State.bFighting)
    {
        if (!State.bFighting)
            return {Lesson::Secure, H::Escape};
        if (!Book.Has(Lesson::Hit))
            return {Lesson::Hit, H::FirstHit, D::Experiment};
        return {Lesson::Defeat, H::Defeat, D::Experiment};
    }
    if (Bag.AtRisk && !Book.Has(Lesson::Secure))
        return {Lesson::Secure, H::Sell, D::Shop};

    if (!Book.Has(Lesson::Move)) return {Lesson::Move, H::Walk};
    if (!Book.Has(Lesson::Launch)) return {Lesson::Launch, H::Launch};
    if (!Book.Has(Lesson::Log)) return {Lesson::Log, H::GatherLog, D::FallenLog};
    if (!Book.Has(Lesson::Scrap)) return {Lesson::Scrap, H::GatherScrap, D::Scrap};

    // A spent log, lost bundle or missing axe must never strand the journal.
    // Conversely, milling and crafting consume proof of earlier work. Use the
    // journal for completed actions and the live pack for remaining costs.
    const bool NeedAxe = !Book.Has(Lesson::Craft) || (!Book.Has(Lesson::Equip) && Bag.Axes < 1);
    if (!Book.Has(Lesson::Timber) || (NeedAxe && Bag.Timber < 2))
    {
        if (Bag.Logs < 1) return {Lesson::Log, H::GatherLog, D::FallenLog};
        return {Lesson::Timber, H::Process, D::Sawmill};
    }
    if (NeedAxe)
    {
        if (Bag.Scrap < 3) return {Lesson::Scrap, H::GatherScrap, D::Scrap};
        return {Lesson::Craft, H::Craft, D::Bench};
    }
    if (!Book.Has(Lesson::Equip)) return {Lesson::Equip, H::Equip};
    if (!Book.Has(Lesson::Hit)) return {Lesson::Hit, H::FirstHit, D::Experiment};
    if (!Book.Has(Lesson::Defeat)) return {Lesson::Defeat, H::Defeat, D::Experiment};
    if (!Book.Has(Lesson::Secure) || (!Book.Has(Lesson::Heal) && !Bag.CanUseBundle))
        return {Lesson::Defeat, H::FightAgain, D::Experiment};
    if (!Book.Has(Lesson::Heal))
        return {Lesson::Heal, H::KeepBundle, D::Experiment};

    if (!Book.Has(Lesson::Save))
    {
        if (!State.bWritable) return {Lesson::Save, H::ReadOnly};
        if (!State.bSupportedPack) return {Lesson::Save, H::UnsupportedPack};
        if (!State.bAtRest) return {Lesson::Save, H::Settle};
        return {Lesson::Save, H::Save};
    }
    if (!State.bAtCamp) return {Lesson::Reload, H::ReturnToCamp, D::Camp};
    if (!State.bSupportedPack) return {Lesson::Reload, H::UnsupportedPack};
    if (!State.bAtRest) return {Lesson::Reload, H::Settle};
    return {Lesson::Reload, H::Reload};
}

// An actual launch request arms a short observation window. Walking off a
// ledge or an invalid aim cannot advance the launch lesson on its own.
struct FLaunchWitness
{
    double Until = -1.0;
    double StartHeight = 0.0;
    void Arm(double Now, double Height)
    {
        Until = Now + 1.5;
        StartHeight = Height;
    }
    void Clear() { Until = -1.0; }
    bool Observe(double Now, double Height, double VerticalSpeed, bool bAirborne)
    {
        if (Until < 0.0) return false;
        if (Now > Until || Now < Until - 1.5) { Clear(); return false; }
        if (!bAirborne || !(VerticalSpeed > 0.0) || !(Height > StartHeight + 10.0)) return false;
        Clear();
        return true;
    }
};
}
