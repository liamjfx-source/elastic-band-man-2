#include "../EBMInventory.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMInventoryTransactions, "EBM.V2.Inventory.Transactions", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEBMInventoryTransactions::RunTest(const FString& Parameters)
{
    using namespace EBMInventory;
    Count Next = 0;
    TestTrue(TEXT("First log"), TryAdd(0, 1, Next) && Next == 1);
    TestFalse(TEXT("Negative additions rejected"), TryAdd(0, -1, Next));
    TestFalse(TEXT("Overdraw rejected"), TryTake(0, 1, Next));
    auto Logs = ProcessLogs(3, 0);
    TestTrue(TEXT("Sawmill consumes 3 logs, produces 6 timber and 30 XP"), Logs.Status == Outcome::Success && Logs.Logs == 0 && Logs.Timber == 6 && Logs.Xp == 30);
    auto Axe = CraftAxe(Logs.Timber, 3, 0);
    TestTrue(TEXT("Axe crafted from timber and scrap"), Axe.Status == Outcome::Success && Axe.Timber == 4 && Axe.Scrap == 0 && Axe.Axes == 1 && Axe.Xp == 50);
    auto Retry = CraftAxe(Axe.Timber, Axe.Scrap, Axe.Axes);
    TestTrue(TEXT("Failed recipe preserves inputs and grants no XP"), Retry.Status == Outcome::MissingMaterials && Retry.Timber == 4 && Retry.Axes == 1 && Retry.Xp == 0);
    auto Full = ProcessLogs(1, MaxCount - 1);
    TestTrue(TEXT("Overflow preserves materials"), Full.Status == Outcome::CountOverflow && Full.Logs == 1 && Full.Timber == MaxCount - 1 && Full.Xp == 0);
    return true;
}
#endif
