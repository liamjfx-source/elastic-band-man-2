#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "BTEGame.generated.h"

struct FBTEFlow;
class ABTECoil;
class ABTEStudio;
class UBTESound;

UCLASS()
class BORNTOESCAPE_API ABTEGameMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABTEGameMode();
    virtual void RestartPlayer(AController* NewPlayer) override;
};

UCLASS()
class BORNTOESCAPE_API ABTEPlayer final : public APlayerController
{
    GENERATED_BODY()
public:
    ABTEPlayer();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    friend class ABTEOverlay;
    TSharedPtr<FBTEFlow> Session;
    UPROPERTY(Transient) TObjectPtr<ABTEStudio> Stage;
    UPROPERTY(Transient) TObjectPtr<ABTECoil> Performer;
    UPROPERTY(Transient) TObjectPtr<UBTESound> Mixer;
    FDelegateHandle SleepNotice,DeactivateNotice;
    void Prepare();
    void Start(bool bContinue);
    void LostFocus();
    void Frame(float Dt);
    void Hold(const FString& Problem);
    void CaptureMode();
};

UCLASS()
class BORNTOESCAPE_API ABTEOverlay final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void Disc(float X,float Y,float Radius,const FLinearColor& Colour);
    void Fill(float X,float Y,float W,float H,float Radius,const FLinearColor& Colour);
};
