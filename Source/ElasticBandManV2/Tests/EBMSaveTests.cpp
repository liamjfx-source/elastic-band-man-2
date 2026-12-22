#include "../EBMSaveCodec.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMSaveArchive,
    "EBM.V2.Persistence.InMemory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEBMSaveArchive::RunTest(const FString& Parameters)
{
    using EBMSaveRules::Status;
    TStrongObjectPtr<UEBMSaveGame> Progress(NewObject<UEBMSaveGame>());
    Progress->Schema = EBMSaveRules::Version;
    Progress->Sequence = 17;
    Progress->XP = {36, 24, 12, 36, 60, 0};
    Progress->Inventory.Add(TEXT("Basic axe"), 1);
    Progress->Inventory.Add(TEXT("Healing bundle"), 2);
    Progress->Inventory.Add(TEXT("Logs"), MAX_int32);
    Progress->Bands = 75;
    Progress->Money = 25;
    Progress->AdventureLoot = 11;
    Progress->AdventureBundles = 1;
    Progress->Special = 45.5f;
    Progress->bAxeEquipped = true;
    Progress->TutorialMilestones = 0x153u;
    Progress->bTutorialEnabled = false;
    Progress->CameraZoom = 780.f;

    TArray<uint8> Bytes;
    if (!TestTrue(TEXT("Encode complete snapshot"), EBMSaveCodec::Encode(*Progress, Bytes))) return false;
    const auto Restored = EBMSaveCodec::Decode(Bytes, false);
    if (!TestTrue(TEXT("UE save round-trip"), Restored.Data && Progress->Matches(*Restored.Data)))
        return false;

    // Distinct secured and unsecured balances must not be combined on load.
    Restored.Data->AdventureLoot = 0;
    Restored.Data->Money += 11;
    TestFalse(TEXT("Tampering with loot protection changes snapshot"), Progress->Matches(*Restored.Data));
    TArray<uint8> Broken = Bytes;
    Broken.Last() ^= 1;
    TestTrue(TEXT("Bad checksum"), EBMSaveCodec::Decode(Broken, false).Info.State == Status::Damaged);
    Broken.Pop();
    TestTrue(TEXT("Partial write"), EBMSaveCodec::Decode(Broken, false).Info.State == Status::Damaged);
    EBMSaveRules::Put32(Bytes.GetData() + 4, 3);
    TestTrue(TEXT("Future envelope"), EBMSaveCodec::Decode(Bytes, false).Info.State == Status::Unsupported);

    Progress->Inventory.Remove(TEXT("Basic axe"));
    TestFalse(TEXT("Cannot equip absent axe"), EBMSaveCodec::Encode(*Progress, Bytes));
    TestTrue(TEXT("Rejected snapshot clears writer buffer"), Bytes.IsEmpty());
    Progress->bAxeEquipped = false;
    Progress->Inventory.Add(TEXT("Stone"), 0);
    TestFalse(TEXT("Quantity must be positive"), Progress->IsValidSnapshot());
    Progress->Inventory.Remove(TEXT("Stone"));
    Progress->Inventory.Add(TEXT("Future item"), 1);
    TestFalse(TEXT("Unknown inventory requires compatible code"), Progress->IsValidSnapshot());

    // Simulate the original unframed v1 object in memory. No disk I/O or fixture
    // path is needed and neither a live save nor a developer's map is modified.
    TStrongObjectPtr<UEBMSaveGame> Legacy(NewObject<UEBMSaveGame>());
    Legacy->Schema = EBMSaveRules::LegacyVersion;
    Legacy->XP.Init(0, EBMProgression::SkillCount);
    Legacy->Sequence = 9;
    Legacy->Inventory.Add(TEXT("Basic axe"), 1);
    Legacy->Money = 29;
    TestFalse(TEXT("V1 is read-only"), EBMSaveCodec::Encode(*Legacy, Bytes));
    if (!TestTrue(TEXT("Create raw UE archive"), UGameplayStatics::SaveGameToMemory(Legacy.Get(), Bytes)))
        return false;
    const auto Imported = EBMSaveCodec::Decode(Bytes, true);
    TestTrue(TEXT("V1 imports without inventing equipment"),
             Imported.Data && Legacy->Matches(*Imported.Data) && !Imported.Data->bAxeEquipped);
    TestTrue(TEXT("No unframed data in v2"), EBMSaveCodec::Decode(Bytes, false).Info.State == Status::Damaged);
    Legacy->Schema = 3;
    Bytes.Reset();
    if (!TestTrue(TEXT("Create future archive"), UGameplayStatics::SaveGameToMemory(Legacy.Get(), Bytes)))
        return false;
    TestTrue(TEXT("Future schema is protected"), EBMSaveCodec::Decode(Bytes, true).Info.State == Status::Unsupported);
    return true;
}
#endif
