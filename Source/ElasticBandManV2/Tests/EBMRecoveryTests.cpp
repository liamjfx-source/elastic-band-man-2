#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../EBMRecovery.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMRecoveryRules,"EBM.Recovery.Rules",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEBMRecoveryRules::RunTest(const FString& Parameters){
    (void)Parameters; const auto D=EBMRecovery::OnDeath(10,99,3,1);
    TestEqual(TEXT("Fee capped by balance"),D.Paid,10); TestEqual(TEXT("Unsecured loot lost"),D.LostMoney,99); TestEqual(TEXT("Unsecured bundles lost"),D.LostBundles,3);
    const auto H=EBMRecovery::Heal(90,100,4,1); TestTrue(TEXT("Healing success"),H.Success); TestEqual(TEXT("Unsecured consumed first"),H.Secured,4); TestEqual(TEXT("Healing capped"),H.Bands,100); return true;
}
#endif
