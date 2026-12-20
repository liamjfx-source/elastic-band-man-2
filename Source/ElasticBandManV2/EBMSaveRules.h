#pragma once
#include "EBMProgression.h"
#include <cstdint>
#include <cmath>
#include <limits>
namespace EBMSaveRules {
inline constexpr int Version = 1;
inline constexpr std::int64_t MaxSequence = (std::numeric_limits<std::int64_t>::max)();
inline bool ValidFields(int version, std::int64_t sequence, const EBMProgression::Xp* xp, int count,
                        int bands, int money, int loot, int bundles, float energy) {
    if(version != Version || sequence <= 0 || !xp || count != EBMProgression::SkillCount ||
       money < 0 || loot < 0 || bundles < 0 || !std::isfinite(energy) || energy < 0 || energy > 100) return false;
    for(int i=0;i<count;++i) if(xp[i]<0 || xp[i]>EBMProgression::MaxXp) return false;
    return bands>0 && bands<=EBMProgression::MaxBands(EBMProgression::LevelForXp(xp[1]));
}
// A zero sequence denotes an absent or invalid slot. Keep the latest valid copy.
constexpr int Latest(std::int64_t a,std::int64_t b) { return a<=0 && b<=0 ? -1 : a>=b ? 0 : 1; }
constexpr int WriteSlot(std::int64_t a,std::int64_t b) { const int i=Latest(a,b); return i<0?0:1-i; }
constexpr std::int64_t NextSequence(std::int64_t a,std::int64_t b) {
    const auto m=a>b?a:b;
    return m==MaxSequence?0:m>0?m+1:1;
}
}
