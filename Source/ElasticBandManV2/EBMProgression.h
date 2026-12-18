#pragma once
#include <cstdint>

// Engine-independent arithmetic used directly by the native Unreal game.
// XP is cumulative. Integer interpolation gives deterministic thresholds.
namespace EBMProgression
{
using Xp = std::int64_t;
constexpr int MaxLevel = 1000;
constexpr int SkillCount = 6;
constexpr Xp ReferenceXpPerHour = 36000;
struct Anchor { int Level; Xp TotalXp; };
constexpr Anchor Anchors[] = {
    {1,0}, {10,1200}, {25,4500}, {50,12000}, {100,36000},
    {250,180000}, {500,720000}, {750,1800000}, {1000,3600000}
};
constexpr int AnchorCount = sizeof(Anchors)/sizeof(Anchors[0]);
constexpr Xp MaxXp = Anchors[AnchorCount-1].TotalXp;
constexpr int ClampLevel(int Level) { return Level < 1 ? 1 : (Level > MaxLevel ? MaxLevel : Level); }
constexpr Xp ClampXp(Xp Total) { return Total < 0 ? 0 : (Total > MaxXp ? MaxXp : Total); }
constexpr Xp RequiredXp(int Level)
{
    Level = ClampLevel(Level);
    for (int I = 1; I < AnchorCount; ++I)
    {
        const Anchor A = Anchors[I-1], B = Anchors[I];
        if (Level <= B.Level)
            return A.TotalXp + (B.TotalXp-A.TotalXp)*(Level-A.Level)/(B.Level-A.Level);
    }
    return MaxXp;
}
constexpr int LevelForXp(Xp Total)
{
    Total = ClampXp(Total);
    int Low = 1, High = MaxLevel;
    while (Low < High)
    {
        const int Mid = Low + (High-Low+1)/2;
        if (RequiredXp(Mid) <= Total) Low = Mid;
        else High = Mid-1;
    }
    return Low;
}
constexpr Xp AwardXp(Xp Current, Xp Amount)
{
    Current = ClampXp(Current);
    // Reject negative awards and saturate without overflow.
    if (Amount <= 0) return Current;
    return Amount >= MaxXp-Current ? MaxXp : Current+Amount;
}
constexpr int MaxBands(int CapacityLevel) { return 100 + 10*(ClampLevel(CapacityLevel)-1); }
constexpr int MaxHit(int ElasticityLevel) { return 5 + ClampLevel(ElasticityLevel); }
constexpr int AttackRangeCm(int ElasticityLevel) { return 1000 + 12*ClampLevel(ElasticityLevel); }
constexpr int GrappleRangeCm(int ElasticityLevel) { return 1200 + 18*ClampLevel(ElasticityLevel); }
// Future systems can use these per-level scalar benefits. They are NOT wired to
// gathering/crafting/construction yet; V2-014/015/022 own those balance changes.
constexpr int EfficiencyBonusBasisPoints(int Level) { return 10*(ClampLevel(Level)-1); }
constexpr int RestoreBandsOnLevelUp(int Bands, int OldLevel, int NewLevel)
{
    const int OldMax = MaxBands(OldLevel), NewMax = MaxBands(NewLevel);
    const int SafeBands = Bands < 0 ? 0 : (Bands > OldMax ? OldMax : Bands);
    return NewMax >= OldMax ? SafeBands + NewMax-OldMax : (SafeBands > NewMax ? NewMax : SafeBands);
}
}
