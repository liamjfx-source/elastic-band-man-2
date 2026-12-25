#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "EBMGornergratRail.generated.h"

class ACharacter;
class UCanvas;
class UTexture2D;
struct FR48Runtime;
struct FMinimalViewInfo;

UENUM(BlueprintType)
enum class ER48Command : uint8
{
    Previous, Next, Wait, Use, Skip, Camera, CentreView, Scenic, ReturnToPlatform,
    ToZermatt, ToFindelbach, ToRiffelalp, ToRiffelberg, ToRotenboden, ToGornergrat, HighRidge, Cab, Route, TicketPanel, NextCall, Matterhorn
};

// Local passenger service. The existing gameplay maps never spawn this class.
UCLASS()
class ELASTICBANDMANV2_API AEBMGornergratRail : public AActor
{
    GENERATED_BODY()
public:
    AEBMGornergratRail();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void CalcCamera(float DeltaSeconds, FMinimalViewInfo& OutResult) override;

    UFUNCTION(BlueprintCallable, Category="R48")
    void Command(ER48Command Action);

    UFUNCTION(BlueprintPure, Category="R48")
    bool HasRider() const;

    void RiderInput(double MouseX,double MouseY,double Wheel,double StickX,double StickY,
                    double ZoomAxis,double Seconds);
    void DrawPanel(UCanvas* TargetCanvas,AHUD* Painter);
    void PressPanel(float X,float Y);
    void ReleasePanel(float X,float Y);
    bool PlatformSpawn(FVector& Centre, FRotator& Facing) const;

private:
    TSharedPtr<FR48Runtime> Run;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RoutePaper;
    bool MakeGeometry();
    void PlaceTrain();
    void UpdateBoards();
    void MovePassenger();
    void RestorePassenger(const FVector& Exit);
    friend class AEBMGornergratMode;
    void PrepareFirstPlatform();
    bool SafeExit(int32 Stop,FVector& Out,float Gap=5.f) const;
    bool AtReturnGate(ACharacter* Hero) const;
    int32 BoardingSide(ACharacter* Hero) const;
    void Smoke(float Seconds);
    void CheckJourneys(float Seconds);
    void CheckViews(float Seconds);
    void CheckProfile(float Seconds);
    void CheckControls(float Seconds);
    void CheckFilm(float Seconds);
    void CheckPlatforms(float Seconds);
    void CheckRampExit(float Seconds);
    void CheckRoute(float Seconds);
    void CheckPanorama(float Seconds);
    friend class AEBMGornergratController;
};

// Opt-in test mode. The normal project game mode, HUD, controls and saves
// are unchanged. Installed only by the isolated rail launcher or map override.
UCLASS()
class ELASTICBANDMANV2_API AEBMGornergratMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AEBMGornergratMode();
    virtual void StartPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    UPROPERTY(Transient)
    TObjectPtr<AEBMGornergratRail> Railway;
};

UCLASS()
class ELASTICBANDMANV2_API AEBMGornergratController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
private:
    bool bWasTouching = false;
    FVector2D LastContact = FVector2D::ZeroVector;
};

UCLASS()
class ELASTICBANDMANV2_API AEBMGornergratHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
