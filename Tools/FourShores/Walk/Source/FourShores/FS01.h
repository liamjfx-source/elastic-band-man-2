#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "FS01.generated.h"

struct FFS01Trip;
class APlayerController;

// This module belongs exclusively to the cold-copy project. No player class, input
// mapping, save slot, time owner or world subsystem is installed into the old game.
UCLASS()
class AFS01Mode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFS01Mode();
};

UCLASS()
class AFS01Visitor final : public ACharacter
{
    GENERATED_BODY()
public:
    AFS01Visitor();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    friend class AFS01Guide;
    TSharedPtr<FFS01Trip> Trip;
    void Walk(APlayerController& PC, float DeltaSeconds);
    void Tour(APlayerController& PC, int32 Index);
    void Recover();
    bool Land(const FVector& DesiredFloor, double Yaw, const FString& LowerSite = FString());
    void Use(int32 Index);
};

UCLASS()
class AFS01Guide final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
