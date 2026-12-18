#include "Misc/AutomationTest.h"
#include "../EBMCombat.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMCombatMathTest, "EBM.Combat.Rules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEBMCombatMathTest::RunTest(const FString& Parameters)
{
    using namespace EBMCombat;
    for(int Level=1; Level<=1000; ++Level)
    {
        const Strike Miss=Resolve(Level,50,10,100,1,1,false);
        TestEqual(TEXT("Miss earns no XP"), Miss.ElasticXp(), 0);
        const Strike Hit=Resolve(Level,50,1,1,1,EBMProgression::MaxHit(Level),true);
        TestEqual(TEXT("Overkill clamps to remaining HP"),Hit.damage,1);
        TestEqual(TEXT("Capacity XP equals damage"),Hit.CapacityXp(),1);
    }
    float Energy=100.f;
    TestTrue(TEXT("First special"), SpendSpecial(Energy));
    TestTrue(TEXT("Second special"), SpendSpecial(Energy));
    TestFalse(TEXT("Insufficient energy"), SpendSpecial(Energy));
    TestEqual(TEXT("Regenerate 50 in 25 seconds"),Recharge(Energy,25.f),50.f);
    return true;
}
#endif
