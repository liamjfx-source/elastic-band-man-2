#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "../EBMWorld.h"
#include "../EBMWoodlandGameMode.h"
#include "R48Transfer.generated.h"

class ACharacter;
struct FR48TransferRuntime;

// These types are available only in the separate, local two-level trial.
UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API UR48TransferInstance final : public UGameInstance
{
    GENERATED_BODY()
public:
    static UR48TransferInstance* Active(UWorld* World);
    static bool ReadyToReturn(ACharacter* Hero);
    bool Arrive(int32& Pounds);
    bool Return(int32 Platform,bool bRiding,ACharacter* Hero,int32 Pounds);
    bool InTransit() const;
    bool AtRail() const;
    TSharedPtr<FR48TransferRuntime> Transit;
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48TransferMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AR48TransferMode();
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    virtual void Tick(float DeltaSeconds) override;
    void UseTransfer();
    void Stop(const TCHAR* Reason);
private:
    TWeakObjectPtr<ACharacter> Walker;
    double Start=0.;
    int32 Frames=0;
    bool bPossessed=false;
    bool bReturning=false,bGrounded=false,bDone=false;
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48TransferController final : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;
private:
    FVector2D OrbitPrev=FVector2D::ZeroVector;
    bool bOrbitPointer=false, bOrbitHeld=false, bOrbitReported=false;
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48TransferHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

// Opt-in full gameplay showcase; the original isolated railway tests stay intact.
UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48ShowcaseMode final : public AEBMWoodlandGameMode
{
    GENERATED_BODY()
public:
    AR48ShowcaseMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    void TryRail(AEBMCharacter* Hero);
private:
    bool bPlaced=false,bReady=false,bFailed=false,bReturning=false;
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48ShowcaseController final : public AEBMController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaSeconds) override;
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48ShowcaseHUD final : public AEBMHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};