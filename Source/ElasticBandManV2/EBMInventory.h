#pragma once
#include <cstdint>
#include <limits>

// Pure arithmetic used by the native game. No gameplay slot/weight limit.
// int32 is the existing prototype save representation; reject rather than wrap.
namespace EBMInventory
{
using Count = std::int32_t;
constexpr Count MaxCount = (std::numeric_limits<Count>::max)();
constexpr bool TryAdd(Count Current, Count Amount, Count& Result)
{
    if (Current < 0 || Amount <= 0 || Amount > MaxCount - Current) return false;
    Result = Current + Amount;
    return true;
}
constexpr bool TryTake(Count Current, Count Amount, Count& Result)
{
    if (Current < 0 || Amount <= 0 || Amount > Current) return false;
    Result = Current - Amount;
    return true;
}
enum class Outcome { Success, MissingMaterials, CountOverflow, InvalidInventory };
struct SawmillResult
{
    Outcome Status;
    Count Logs, Timber, Processed, Xp;
};
// Process all logs (2 timber/log). Entire transaction must fit; no partial loss.
constexpr SawmillResult ProcessLogs(Count Logs, Count Timber)
{
    if (Logs < 0 || Timber < 0) return {Outcome::InvalidInventory, Logs, Timber, 0, 0};
    if (Logs == 0) return {Outcome::MissingMaterials, Logs, Timber, 0, 0};
    if (Logs > (MaxCount - Timber) / 2) return {Outcome::CountOverflow, Logs, Timber, 0, 0};
    // Award() separately saturates against the progression XP cap.
    const Count XP = Logs > MaxCount / 10 ? MaxCount : Logs * 10;
    return {Outcome::Success, 0, Timber + Logs * 2, Logs, XP};
}
struct AxeResult
{
    Outcome Status;
    Count Timber, Scrap, Axes, Xp;
};
// Prototype recipe: 2 timber + 3 scrap -> 1 basic axe. Preserve all inputs on failure.
constexpr AxeResult CraftAxe(Count Timber, Count Scrap, Count Axes)
{
    if (Timber < 0 || Scrap < 0 || Axes < 0) return {Outcome::InvalidInventory, Timber, Scrap, Axes, 0};
    if (Timber < 2 || Scrap < 3) return {Outcome::MissingMaterials, Timber, Scrap, Axes, 0};
    if (Axes == MaxCount) return {Outcome::CountOverflow, Timber, Scrap, Axes, 0};
    return {Outcome::Success, Timber - 2, Scrap - 3, Axes + 1, 50};
}
}
