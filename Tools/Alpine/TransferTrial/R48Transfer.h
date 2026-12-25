#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "R48Transfer.generated.h"

class ACharacter;
namespace EBMAlpine { class Service; }
struct FR48TransferRuntime;

// These types are available only in the separate, local two-level trial.
UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API UR48TransferInstance final : public UGameInstance
{
    GENERATED_BODY()
public:
    static UR48TransferInstance* Active(UWorld* World);
    static bool ReadyToReturn(ACharacter* Hero);
    bool Arrive(int32& Pounds,EBMAlpine::Service& Train,bool& Small);
    bool Return(int32 Platform,bool bRiding,ACharacter* Hero,int32 Pounds,
                const EBMAlpine::Service& Train,bool Small);
    bool InTransit() const;
    bool AtRail() const;
    int32 LoopIndex() const;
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
    virtual void PlayerTick(float DeltaTime) override;
    // Implemented only in the optional, isolated UnifiedAtlas copy.
    bool bMiniMapExpanded=false,bAtlasInitialized=false;
    double AtlasZoom=12.;
    FVector2D AtlasCenter=FVector2D::ZeroVector;
    TOptional<FVector2D> AtlasPin;
    FString AtlasPinLabel,AtlasNotice;
    void ResetUnifiedAtlas(bool Whole=false);
    void PanUnifiedAtlas(FVector2D Delta);
    void ZoomUnifiedAtlas(double Steps,FVector2D Pointer);
    void ClickUnifiedAtlas(FVector2D Click,const struct FEBMMiniMapOverview& Overview);
    void FocusRailway();
    bool HandleAtlas(float Seconds,bool bAtGate);
};

UCLASS(Transient,NotBlueprintable)
class ELASTICBANDMANV2_API AR48TransferHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void DrawUnifiedAtlas(const class AEBMCharacter& Hero);
};
