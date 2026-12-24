#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "EBMDayNightCycle.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMDayNightMath, "EBM.Environment.ClockAndRooms",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FEBMDayNightMath::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Real-time day"), EBMDayNight::Clock(9.0, 3600.0), 9.0);
    TestEqual(TEXT("Midnight wraps"), EBMDayNight::Clock(18.0, 900.0), 0.0);
    TestEqual(TEXT("No direct sun below the horizon"), EBMDayNight::Sample(2.0, 34.0).Direct, 0.0);
    EBMDayNight::Room Group;
    TestTrue(TEXT("Valid night group"), EBMDayNight::ReadRoom("ebm_night=home.6b", Group));
    TestEqual(TEXT("Evening glow"), EBMDayNight::Window(Group, 19.0), 1.0);
    TestEqual(TEXT("Sleeping room"), EBMDayNight::Window(Group, 3.0), 0.0);
    TestEqual(TEXT("Low cost budget"), EBMDayNight::LightBudget(8, true), 0);
    return true;
}

namespace
{
template<class T>
T* EBMTestComponent(UWorld* World, const TCHAR* ActorTag)
{
    auto* Item = World->SpawnActor<AActor>();
    if (!Item) return nullptr;
    Item->Tags.Add(FName(ActorTag));
    T* Component = NewObject<T>(Item);
    Item->SetRootComponent(Component);
    Component->SetMobility(EComponentMobility::Movable);
    Component->RegisterComponent();
    return Component;
}
}

// Exercise the actual actor's binding and restoration in an isolated transient
// game world. No dependency on editor-only libraries or a private level.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEBMDayNightBinding, "EBM.Environment.BindAndRestore",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FEBMDayNightBinding::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Transient world"), World)) return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    auto* Sun = EBMTestComponent<UDirectionalLightComponent>(World, TEXT("EBM_VISUAL=light.Sun"));
    auto* Sky = EBMTestComponent<USkyLightComponent>(World, TEXT("EBM_VISUAL=light.SkyFill"));
    auto* Fog = EBMTestComponent<UExponentialHeightFogComponent>(World, TEXT("EBM_VISUAL=light.Fog"));
    auto* Manual = EBMTestComponent<UPointLightComponent>(World, TEXT("EBM_MANUAL"));
    auto* Local = EBMTestComponent<UPointLightComponent>(World, TEXT("WindowGlow"));
    auto* Clock = World->SpawnActor<AEBMDayNightCycle>();
    if (!Sun || !Sky || !Fog || !Manual || !Local || !Clock)
    {
        AddError(TEXT("Could not spawn transient light rig"));
        return false;
    }

    const FRotator Noon(-34.0, -38.0, 0.0);
    Sun->SetWorldRotation(Noon);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(18000.0f);
    Sky->SetIntensity(0.85f);
    Fog->SetFogDensity(0.02f);
    for (auto* Light : {Manual, Local})
    {
        Light->SetCastShadows(false);
        Light->SetIntensity(42.0f);
        Light->ComponentTags.Add(FName(TEXT("EBM_NIGHT=Public.42")));
    }
    Clock->bLowCost = true;
    Clock->FreezeClock(true);
    if (!TestTrue(TEXT("Tagged rig bound"), Clock->StartCycle())) return false;
    Clock->SetHour(0);
    TestEqual(TEXT("Midnight direct light"), Sun->Intensity, 0.0f);
    TestTrue(TEXT("Night ambient retained"), Sky->Intensity > 0.0f && Sky->Intensity < 0.85f);
    TestEqual(TEXT("No extra mobile light"), Local->Intensity, 0.0f);
    TestEqual(TEXT("Manual switch protected"), Manual->Intensity, 42.0f);
    Clock->SetHour(6.25);
    TestTrue(TEXT("Dawn mist"), Fog->FogDensity > 0.02f);

    Local->SetIntensity(17.0f);
    Clock->RefreshRooms();
    Clock->SetHour(12);
    TestEqual(TEXT("External control retained"), Local->Intensity, 17.0f);
    Clock->SetHour(20);
    Clock->StopCycle();
    TestTrue(TEXT("Sun orientation restored"), Sun->GetComponentRotation().Equals(Noon, 0.001));
    TestEqual(TEXT("Noon lux restored"), Sun->Intensity, 18000.0f);
    TestEqual(TEXT("Sky fill restored"), Sky->Intensity, 0.85f);
    TestEqual(TEXT("Fog restored"), Fog->FogDensity, 0.02f);
    TestEqual(TEXT("External fixture untouched on stop"), Local->Intensity, 17.0f);
    return true;
}
#endif
