#include "EBMAdventureRules.h"
#include "EBMCombat.h"
#include "EBMRecovery.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace EBMAdventure;

static void TestOrderAndRecovery()
{
    Journal Book{};
    Supplies Bag{};
    Book.Record(Lesson::Reload);
    Book.Record(Lesson::Save);
    Book.Record(Lesson::Count);
    assert(Book.Completed() == 0);
    for (Lesson Action : {Lesson::Move, Lesson::Launch, Lesson::Log, Lesson::Scrap})
    {
        assert(Next(Book, Bag) == Action);
        Book.Record(Action);
    }
    assert(Next(Book, Bag) == Lesson::Log);
    Bag.Logs = 1;
    assert(Next(Book, Bag) == Lesson::Timber);
    Book.Record(Lesson::Timber);
    Bag.Logs = 0;
    Bag.Timber = 2;
    assert(Next(Book, Bag) == Lesson::Scrap);
    Bag.Scrap = 3;
    assert(Next(Book, Bag) == Lesson::Craft);
    Book.Record(Lesson::Craft);
    Bag = {};
    assert(Next(Book, Bag) == Lesson::Log);
    Bag.Axes = 1;
    assert(Next(Book, Bag) == Lesson::Equip);
    Book.Record(Lesson::Equip);
    assert(Next(Book, Bag) == Lesson::Hit);
    Book.Record(Lesson::Hit);
    Book.Record(Lesson::Defeat);
    assert(Next(Book, Bag) == Lesson::Defeat); // lost unsecured loot
    Bag.AtRisk = true;
    assert(Next(Book, Bag) == Lesson::Secure);
    Bag.CanUseBundle = true;
    assert(Next(Book, Bag) == Lesson::Heal);
    Book.Record(Lesson::Heal);
    Book.Record(Lesson::Secure);
    assert(Next(Book, Bag) == Lesson::Save);
    const Flags Pending = Book.ForSave();
    Book.Saved(false);
    assert(!Book.Has(Lesson::Save));
    Book.Saved(true);
    assert(Book.Earned == Pending && Next(Book, Bag) == Lesson::Reload);
    Journal Fresh{};
    Fresh.Restored(Pending);
    assert(Fresh.Completed() == static_cast<int>(Lesson::Count));
    assert(Next(Fresh, {}) == Lesson::Count);

    // Every incomplete subset, even a partial save that has stray flags.
    for (Flags Bits = 0; Bits < BeforeSave; ++Bits)
    {
        Journal Partial{Bits};
        assert(Partial.ForSave() == Bits);
        Partial.Restored(Bits | Bit(Lesson::Save) | Bit(Lesson::Reload));
        assert(Partial.Earned == Bits);
        assert(Next(Partial, {}) != Lesson::Count);
    }
    // No forced order or missed credit if the player disables the guide.
    Journal Reverse;
    for (int I = static_cast<int>(Lesson::Heal); I >= 0; --I)
    {
        Reverse.Record(static_cast<Lesson>(I));
        Reverse.Record(static_cast<Lesson>(I));
    }
    assert(Reverse.Earned == BeforeSave);
    assert(Next(Reverse, {}) == Lesson::Save);
}

static void TestJobAndSkills()
{
    bool Axe = false;
    assert(!ToggleAxe(0, Axe) && !Axe);
    assert(ToggleAxe(1, Axe) && Axe);
    assert(ToggleAxe(1, Axe) && !Axe);
    assert(ToggleAxe(EBMInventory::MaxCount, Axe) && Axe);
    assert(!ToggleAxe(-1, Axe) && !Axe);
    for (int Level = 1; Level <= 1000; ++Level)
    {
        const auto Bar = Progress(EBMProgression::RequiredXp(Level));
        assert(Bar.Level == Level && Bar.Span > 0);
        if (Level == 1000) assert(Bar.Current == Bar.Span && !Bar.ToNext);
        else assert(Bar.Current == 0 && Bar.ToNext == Bar.Span);
        for (Work Task : {Work::Logs, Work::Stone, Work::Scrap, Work::Saw,
                          Work::Bench, Work::Construction})
        {
            const double Bare = JobSeconds(Task, Level, false);
            const double With = JobSeconds(Task, Level, true);
            if (Task == Work::Logs) assert(With < Bare);
            else assert(With == Bare);
            if (Level < 1000) assert(JobSeconds(Task, Level + 1, true) < With);
            Job Pending;
            Pending.Start(100.0, Task, Level, true);
            assert(Pending.Duration == With && Pending.Duration > 0.0);
            assert(!Pending.Finish(100, true) && Pending.Active());
            assert(Pending.Fraction(100.0 + With * 0.5) > 0.49);
            assert(Pending.Fraction(100.0 + With * 0.5) < 0.51);
            assert(!Pending.Finish(105, false) && !Pending.Active());
            assert(!Pending.Finish(110, true));
            Pending.Start(1000.0, Task, Level, true);
            assert(Pending.Finish(Pending.ReadyAt, true));
            assert(!Pending.Finish(1200.0, true));
        }
    }
    assert(Progress(-1).Level == 1);
    assert(Progress((std::numeric_limits<std::int64_t>::max)()).Level == 1000);
    assert(Progress(EBMProgression::RequiredXp(204) - 1).ToNext == 1);
}

// A portable transaction replay, not a gameplay or USaveGame test.
static void TestStarterRoute()
{
    Journal Book;
    Book.Record(Lesson::Move);
    Book.Record(Lesson::Launch);
    int Logs = 0, Scrap = 0;
    assert(EBMInventory::TryAdd(Logs, 1, Logs));
    Book.Record(Lesson::Log);
    for (int I = 0; I < 3; ++I) assert(EBMInventory::TryAdd(Scrap, 1, Scrap));
    Book.Record(Lesson::Scrap);
    const auto Mill = EBMInventory::ProcessLogs(Logs, 0);
    assert(Mill.Processed == 1 && Mill.Timber == 2);
    Book.Record(Lesson::Timber);
    const auto Tool = EBMInventory::CraftAxe(Mill.Timber, Scrap, 0);
    assert(Tool.Axes == 1 && !Tool.Timber && !Tool.Scrap);
    Book.Record(Lesson::Craft);
    bool Equipped = false;
    assert(ToggleAxe(Tool.Axes, Equipped));
    Book.Record(Lesson::Equip);
    int HP = 62, EarnedXP = 0;
    float Energy = 100.0f;
    assert(EBMCombat::SpendSpecial(Energy));
    for (int Round = 0; HP && Round < 32; ++Round)
    {
        const auto Hit = EBMCombat::Resolve(1, 1, HP, Round == 1 ? 100 : 1, 100, 5, Round == 0);
        if (Round == 1) assert(Hit.damage == 0 && !Hit.ElasticXp());
        if (Hit.damage > 0) Book.Record(Lesson::Hit);
        HP -= Hit.damage;
        EarnedXP += Hit.ElasticXp();
    }
    assert(!HP && EarnedXP == 62 * 4);
    Book.Record(Lesson::Defeat);
    const auto Loot = EBMCombat::AddLoot(0, 1);
    const auto Secured = EBMRecovery::Secure(0, Loot, 0, 1);
    assert(Secured.Success && Secured.Bundles == 1 && Secured.Money == 25);
    Book.Record(Lesson::Secure);
    const auto Heal = EBMRecovery::Heal(100 - EBMCombat::EnemyDamage(1), 100, Secured.Bundles, 0);
    assert(Heal.Success && Heal.Bands == 100 && !Heal.Secured);
    Book.Record(Lesson::Heal);
    const auto ToDisk = Book.ForSave();
    assert(EBMSaveRules::ValidPreferences(Equipped, Tool.Axes, ToDisk, 480.0f));
    Book.Saved(true);
    Journal Loaded;
    Loaded.Restored(ToDisk);
    assert(Loaded.Earned == All);
}

int main()
{
    TestOrderAndRecovery();
    TestJobAndSkills();
    TestStarterRoute();
    std::puts("Adventure rules passed: 2047 incomplete journals, 6000 timed jobs, axe, recovery and route");
}
