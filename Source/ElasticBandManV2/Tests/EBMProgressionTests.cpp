#include "Misc/AutomationTest.h"
#include "../EBMProgression.h"
#if WITH_DEV_AUTOMATION_TESTS
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMProgressionBoundaries, "EBM.Progression.Boundaries", EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FEBMProgressionBoundaries::RunTest(const FString& Parameters)
{
    using namespace EBMProgression;
    for (int L=1; L<=MaxLevel; ++L)
    {
        const Xp T = RequiredXp(L);
        TestEqual(TEXT("Exact level threshold"), LevelForXp(T), L);
        if (L>1)
        {
            TestTrue(TEXT("Strictly increasing thresholds"), T>RequiredXp(L-1));
            TestEqual(TEXT("One XP below threshold"), LevelForXp(T-1), L-1);
            TestTrue(TEXT("Every capacity level adds health"), MaxBands(L)>MaxBands(L-1));
            TestTrue(TEXT("Every elasticity level adds damage"), MaxHit(L)>MaxHit(L-1));
        }
    }
    for (const Anchor A : Anchors) TestEqual(TEXT("Milestone XP"), static_cast<int64>(RequiredXp(A.Level)), static_cast<int64>(A.TotalXp));
    TestEqual(TEXT("Negative XP"), LevelForXp(-1), 1);
    TestEqual(TEXT("Huge XP"), LevelForXp(std::numeric_limits<Xp>::max()), MaxLevel);
    TestEqual(TEXT("Overflow-safe award"), static_cast<int64>(AwardXp(MaxXp-1,std::numeric_limits<Xp>::max())), static_cast<int64>(MaxXp));
    TestEqual(TEXT("Negative award ignored"), static_cast<int64>(AwardXp(42,-12)), int64(42));
    TestEqual(TEXT("Capacity level up retains missing health"), RestoreBandsOnLevelUp(70,1,3), 90);
    return true;
}
#endif
