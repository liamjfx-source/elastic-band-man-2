#include "EBMDayNightCycle.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameters.h"

DEFINE_LOG_CATEGORY_STATIC(LogEBMDayNight, Log, All);

namespace
{
const FName EBMSunTag(TEXT("EBM_VISUAL=light.Sun"));
const FName EBMSkyTag(TEXT("EBM_VISUAL=light.SkyFill"));
const FName EBMFogTag(TEXT("EBM_VISUAL=light.Fog"));
const FName EBMManualTag(TEXT("EBM_MANUAL"));
const FName EBMNightParameter(TEXT("EBM_Night"));

FLinearColor EBMTint(const FLinearColor& Base, EBMDayNight::RGB Scale)
{
    return Base * FLinearColor(static_cast<float>(Scale.R),
        static_cast<float>(Scale.G), static_cast<float>(Scale.B), 1.0f);
}

bool EBMRoomTag(const UActorComponent* Component, EBMDayNight::Room& Schedule)
{
    if (Component->ComponentHasTag(EBMManualTag)) return false;
    bool bFound = false;
    for (FName Tag : Component->ComponentTags)
    {
        const FString Text = Tag.ToString().ToLower();
        if (!Text.StartsWith(TEXT("ebm_night="))) continue;
        if (bFound || !EBMDayNight::ReadRoom(TCHAR_TO_UTF8(*Text), Schedule)) return false;
        bFound = true;
    }
    return bFound;
}

template<class T>
bool EBMBindUnique(AActor* Actor, TWeakObjectPtr<T>& Target)
{
    if (Target.IsValid() || Actor->ActorHasTag(EBMManualTag)) return false;
    TInlineComponentArray<T*> Components;
    Actor->GetComponents(Components);
    if (Components.Num() != 1 || !IsValid(Components[0]) ||
        !Components[0]->IsRegistered() || Components[0]->GetMobility() != EComponentMobility::Movable ||
        Components[0]->ComponentHasTag(EBMManualTag)) return false;
    Target = Components[0];
    return true;
}
}

AEBMDayNightCycle::AEBMDayNightCycle()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Clock")));
}

void AEBMDayNightCycle::BeginPlay()
{
    Super::BeginPlay();
    if (bStartAtBeginPlay) StartCycle();
}

void AEBMDayNightCycle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopCycle();
    Super::EndPlay(EndPlayReason);
}

bool AEBMDayNightCycle::BindDaylight()
{
    Sun.Reset();
    SkyFill.Reset();
    Fog.Reset();
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Item = *It;
        const auto* Other = Cast<AEBMDayNightCycle>(Item);
        if (Other && Other != this && Other->bActive) return false;
        if (Item->ActorHasTag(EBMSunTag) && !EBMBindUnique(Item, Sun)) return false;
        if (Item->ActorHasTag(EBMSkyTag) && !EBMBindUnique(Item, SkyFill)) return false;
        if (Item->ActorHasTag(EBMFogTag) && !EBMBindUnique(Item, Fog)) return false;
    }

    if (!Sun.IsValid() || !SkyFill.IsValid() || !Sun->bAtmosphereSunLight) return false;
    NoonRotation = Sun->GetComponentRotation();
    SunLux = Sun->Intensity;
    SkyIntensity = SkyFill->Intensity;
    if (!EBMDayNight::Finite(NoonRotation.Pitch) || !EBMDayNight::Finite(NoonRotation.Yaw) ||
        !EBMDayNight::Finite(NoonRotation.Roll) || NoonRotation.Pitch > -18.0 || NoonRotation.Pitch < -85.0 ||
        !EBMDayNight::Finite(SunLux) || SunLux <= 0 || !EBMDayNight::Finite(SkyIntensity) || SkyIntensity <= 0)
        return false;

    NoonSun = Sun->GetLightColor();
    NoonSky = SkyFill->GetLightColor();
    if (Fog.IsValid())
    {
        FogDensity = Fog->FogDensity;
        NoonFog = Fog->FogInscatteringLuminance;
        if (!EBMDayNight::Finite(FogDensity) || FogDensity < 0.0f) return false;
    }
    return true;
}

bool AEBMDayNightCycle::StartCycle()
{
    if (bActive) return true;
    UWorld* World = GetWorld();
    if (!World || !World->IsGameWorld() || World->GetNetMode() != NM_Standalone) return false;
    if (!BindDaylight())
    {
        UE_LOG(LogEBMDayNight, Warning,
            TEXT("Cycle inactive. Check controller count, unique movable Sun/SkyFill tags, noon pitch, lux, and optional movable Fog."));
        return false;
    }

    bEconomy = bLowCost;
#if PLATFORM_ANDROID || PLATFORM_IOS
    bEconomy = true;
#endif
    AnchorHour = EBMDayNight::Wrap(StartHour);
    AnchorSeconds = World->GetRealTimeSeconds();
    bActive = true;
    SetActorTickInterval(bEconomy ? 1.0f : 0.25f);
    SetActorTickEnabled(true);
    RefreshRooms();
    return bActive;
}

double AEBMDayNightCycle::GetHour() const
{
    if (!bActive) return EBMDayNight::Wrap(StartHour);
    if (bFrozen) return AnchorHour;
    return EBMDayNight::Clock(AnchorHour, GetWorld()->GetRealTimeSeconds() - AnchorSeconds);
}

void AEBMDayNightCycle::SetHour(double Hours)
{
    if (!EBMDayNight::Finite(Hours)) return;
    if (!bActive)
    {
        StartHour = EBMDayNight::Wrap(Hours);
        return;
    }
    AnchorHour = EBMDayNight::Wrap(Hours);
    AnchorSeconds = GetWorld()->GetRealTimeSeconds();
    UpdateLighting();
}

void AEBMDayNightCycle::FreezeClock(bool bFreeze)
{
    if (bFrozen == bFreeze) return;
    if (bActive)
    {
        AnchorHour = GetHour();
        AnchorSeconds = GetWorld()->GetRealTimeSeconds();
    }
    bFrozen = bFreeze;
}

void AEBMDayNightCycle::BindWindow(UStaticMeshComponent* Mesh, const EBMDayNight::Room& Schedule)
{
    for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
    {
        UMaterialInterface* Parent = Mesh->GetMaterial(Slot);
        if (!IsValid(Parent) || Parent->IsA<UMaterialInstanceDynamic>()) continue;
        float Original = 0.0f;
        if (!Parent->GetScalarParameterValue(FHashedMaterialParameterInfo(EBMNightParameter), Original, false)
            || Original != 0.0f) continue;

        auto* Instance = UMaterialInstanceDynamic::Create(Parent, Mesh);
        if (!Instance) continue;
        FWindow& Window = Windows.AddDefaulted_GetRef();
        Window.Mesh = Mesh;
        Window.Instance = Instance;
        Window.Slot = Slot;
        Window.Schedule = Schedule;
        if (Mesh->OverrideMaterials.IsValidIndex(Slot))
            Window.OriginalOverride = Mesh->OverrideMaterials[Slot].Get();
        Mesh->SetMaterial(Slot, Instance);
    }
}

void AEBMDayNightCycle::RefreshRooms()
{
    if (!bActive) return;
    ReleaseRooms();
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(EBMManualTag)) continue;
        TInlineComponentArray<USceneComponent*> Components;
        It->GetComponents(Components);
        for (USceneComponent* Component : Components)
        {
            EBMDayNight::Room Schedule;
            if (!IsValid(Component) || !Component->IsRegistered() || !EBMRoomTag(Component, Schedule)) continue;
            if (auto* Mesh = Cast<UStaticMeshComponent>(Component))
                BindWindow(Mesh, Schedule);
            else if (auto* Light = Cast<ULocalLightComponent>(Component))
            {
                if (ReleasedLights.Contains(TWeakObjectPtr<ULocalLightComponent>(Light)) ||
                    Light->CastShadows || Light->GetMobility() != EComponentMobility::Movable ||
                    !EBMDayNight::Finite(Light->Intensity) || Light->Intensity <= 0.0f) continue;
                FFixture& Fixture = Fixtures.AddDefaulted_GetRef();
                Fixture.Component = Light;
                Fixture.Schedule = Schedule;
                Fixture.NightIntensity = Fixture.Applied = Light->Intensity;
            }
        }
    }
    UE_LOG(LogEBMDayNight, Display,
        TEXT("Cycle bound. Windows %d, fixtures %d, local light budget %d, height fog %d"),
        Windows.Num(), Fixtures.Num(), EBMDayNight::LightBudget(LocalLightBudget, bEconomy),
        Fog.IsValid() ? 1 : 0);
    UpdateLighting();
}

void AEBMDayNightCycle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bActive) UpdateLighting();
}

void AEBMDayNightCycle::UpdateLighting()
{
    if (!Sun.IsValid() || !SkyFill.IsValid())
    {
        StopCycle();
        return;
    }
    const double Hours = GetHour();
    const EBMDayNight::Sky Frame = EBMDayNight::Sample(Hours, -NoonRotation.Pitch);
    Sun->SetWorldRotation(FRotator(Frame.Pitch, NoonRotation.Yaw + Frame.YawOffset, NoonRotation.Roll));
    Sun->SetIntensity(SunLux * static_cast<float>(Frame.Direct));
    Sun->SetLightColor(EBMTint(NoonSun, Frame.SunTint), true);
    SkyFill->SetIntensity(SkyIntensity * static_cast<float>(Frame.Fill));
    SkyFill->SetLightColor(EBMTint(NoonSky, Frame.SkyTint));
    if (Fog.IsValid())
    {
        Fog->SetFogDensity(FogDensity * static_cast<float>(Frame.Haze));
        Fog->SetFogInscatteringColor(EBMTint(NoonFog, Frame.FogTint));
    }

    for (FWindow& Window : Windows)
    {
        if (!Window.Instance.IsValid() || !Window.Mesh.IsValid() ||
            Window.Mesh->GetMaterial(Window.Slot) != Window.Instance.Get()) continue;
        const float Level = static_cast<float>(EBMDayNight::Window(Window.Schedule, Hours));
        if (Window.Applied == Level) continue;
        Window.Instance->SetScalarParameterValue(EBMNightParameter, Level);
        Window.Applied = Level;
    }
    UpdateFixtures(Hours);
}

void AEBMDayNightCycle::UpdateFixtures(double Hours)
{
    if (Fixtures.IsEmpty()) return;
    Nearby.Reset();
    FVector View = FVector::ZeroVector;
    FRotator ViewRotation = FRotator::ZeroRotator;
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    const int32 Budget = PC ? EBMDayNight::LightBudget(LocalLightBudget, bEconomy) : 0;
    if (Budget > 0) PC->GetPlayerViewPoint(View, ViewRotation);

    const double Radius = EBMDayNight::Finite(LocalLightDistanceCm) ?
        FMath::Clamp(LocalLightDistanceCm, 100.0, 20000.0) : 0.0;
    for (int32 I = 0; I < Fixtures.Num(); ++I)
    {
        FFixture& Fixture = Fixtures[I];
        Fixture.Target = 0;
        auto* Light = Fixture.Component.Get();
        if (!Light) continue;
        // Relinquish ownership if a gameplay system took over the light.
        if (Light->Intensity != Fixture.Applied)
        {
            ReleasedLights.Add(Fixture.Component);
            Fixture.Component.Reset();
            continue;
        }
        if (Budget == 0 || !Light->IsVisible()) continue;
        const double Level = EBMDayNight::Window(Fixture.Schedule, Hours);
        if (Level <= 0.0) continue;
        const double Distance = FVector::Dist(View, Light->GetComponentLocation());
        const double Weight = Level * EBMDayNight::DistanceWeight(Distance, Radius);
        if (Weight > 0.0) Nearby.Add(FDistance{I, EBMDayNight::RankCm(Distance, Radius, Level), Weight});
    }

    Nearby.Sort([](const FDistance& A, const FDistance& B) {
        return A.RankCm == B.RankCm ? A.Index < B.Index : A.RankCm < B.RankCm;
    });
    const int32 Count = FMath::Min(Budget, Nearby.Num());
    const double Cutoff = Nearby.Num() > Count ? Nearby[Count].RankCm : Radius;
    for (int32 I = 0; I < Count; ++I)
    {
        FFixture& Fixture = Fixtures[Nearby[I].Index];
        const double Weight = Nearby[I].Weight * EBMDayNight::BudgetWeight(Nearby[I].RankCm, Cutoff);
        Fixture.Target = Fixture.NightIntensity * static_cast<float>(Weight);
    }
    for (FFixture& Fixture : Fixtures)
    {
        if (!Fixture.Component.IsValid() || Fixture.Applied == Fixture.Target) continue;
        Fixture.Component->SetIntensity(Fixture.Target);
        Fixture.Applied = Fixture.Target;
    }
}

void AEBMDayNightCycle::ReleaseRooms()
{
    for (FWindow& Window : Windows)
    {
        if (Window.Mesh.IsValid() && Window.Instance.IsValid() &&
            Window.Mesh->GetMaterial(Window.Slot) == Window.Instance.Get())
            Window.Mesh->SetMaterial(Window.Slot, Window.OriginalOverride.Get());
    }
    Windows.Reset();
    for (FFixture& Fixture : Fixtures)
    {
        if (!Fixture.Component.IsValid()) continue;
        if (Fixture.Component->Intensity == Fixture.Applied)
            Fixture.Component->SetIntensity(Fixture.NightIntensity);
        else
            ReleasedLights.Add(Fixture.Component);
    }
    Fixtures.Reset();
    Nearby.Reset();
}

void AEBMDayNightCycle::StopCycle()
{
    if (!bActive) return;
    bActive = false;
    SetActorTickEnabled(false);
    ReleaseRooms();
    ReleasedLights.Reset();
    if (Sun.IsValid())
    {
        Sun->SetWorldRotation(NoonRotation);
        Sun->SetIntensity(SunLux);
        Sun->SetLightColor(NoonSun, true);
    }
    if (SkyFill.IsValid())
    {
        SkyFill->SetIntensity(SkyIntensity);
        SkyFill->SetLightColor(NoonSky);
    }
    if (Fog.IsValid())
    {
        Fog->SetFogDensity(FogDensity);
        Fog->SetFogInscatteringColor(NoonFog);
    }
    Sun.Reset();
    SkyFill.Reset();
    Fog.Reset();
}
