#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "StretchTargeting/EBMStretchTargetNative.h"
#include "EBMWorld.generated.h"
class UAnimSequence; class USpringArmComponent; class UCameraComponent; class UStaticMeshComponent;
UENUM()
enum class EEBMKind : uint8 { Scenery, Tree, Rock, Scrap, Sawmill, Workbench, Shop, Enemy, Hospital, Tent };
UENUM()
enum class EEBMSkill : uint8 { Elasticity, Capacity, Gathering, Salvaging, Crafting, Construction };
UCLASS()
class ELASTICBANDMANV2_API AEBMNode : public AActor {
 GENERATED_BODY()
public:
 AEBMNode();
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Shape;
 UPROPERTY() EEBMKind Kind=EEBMKind::Scenery;
 UPROPERTY() FString Label;
 UPROPERTY() int32 HP=100;
 UPROPERTY() int32 MaxHP=100;
 UPROPERTY() int32 Level=1;
 UPROPERTY() float NextAttack=0;
 UPROPERTY() float RespawnAt=0;
 UPROPERTY() bool bDepleted=false;
 bool bHasHome=false; FVector Home=FVector::ZeroVector; double HomeRadius=0;
 void SetHome(const FVector& Point,double Radius); bool WithinHome(const FVector& Point) const; void ReturnHome();
 void Configure(EEBMKind K,const FString& Name,const FVector& Size,const FLinearColor& Color,int32 Difficulty=1);
};
UCLASS()
class ELASTICBANDMANV2_API AEBMCharacter : public ACharacter {
 GENERATED_BODY()
public:
 AEBMCharacter(const FObjectInitializer& ObjectInitializer=FObjectInitializer::Get());
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Arm;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Proxy;
 UPROPERTY() TObjectPtr<UAnimSequence> WalkClip;
 UPROPERTY() TObjectPtr<UAnimSequence> RunClip;
 UPROPERTY() TArray<int64> XP;
 UPROPERTY() TMap<FString,int32> Inventory;
 UPROPERTY() int32 Bands=100;
 UPROPERTY() int32 Money=0;
 UPROPERTY() int32 AdventureLoot=0;
 UPROPERTY() int32 AdventureBundles=0;
 UPROPERTY() float Special=100;
 UPROPERTY() FString Notice=TEXT("Welcome to the woodland. Tap a tree, rock or enemy.");
 UPROPERTY() FString Mode=TEXT("Move");
 UPROPERTY() TObjectPtr<AEBMNode> Target;
 UPROPERTY() TArray<TObjectPtr<AEBMNode>> Aggro;
 FVector Anchor=FVector::ZeroVector; bool bGrappling=false,bRunning=false,bCharging=false; float Charge=0,NextAction=0,NoticeUntil=0; double NextCombatAt=0; TWeakObjectPtr<AEBMNode> PendingSpecial;
 int32 Level(EEBMSkill Skill) const;
 int32 MaxBands() const;
 void Award(EEBMSkill Skill,int32 Amount); bool AddItem(const FString& Item,int32 Amount); bool TakeItem(const FString& Item,int32 Amount);
 void Notify(const FString& Text); void Select(AEBMNode* Node); void Act(); void Ping(bool bSpecial); void Heal(); void BeginGrapple(const FVector& Point); void EndGrapple(); void ReleaseJump(); void Recover();
};
UCLASS()
class ELASTICBANDMANV2_API AEBMController : public APlayerController {
 GENERATED_BODY()
public:
 virtual void BeginPlay() override; virtual void PlayerTick(float DeltaSeconds) override;
 void ClickAt(float X,float Y); void StartGrab(float X,float Y); void ApplyLook(float X,float Y); void SetMode(int32 Index);
 virtual void FlushPressedKeys() override;
 virtual void OnUnPossess() override;
 void CancelLocationPing();
 void DrawLocationPing(AHUD& HUD);
 // Keep the Classic Coil animation hooks in step with the accepted gesture.
 TWeakObjectPtr<AEBMCharacter> StretchOwner,StretchFlightOwner;
 float StretchChargeFraction=0;

 bool WasMouse=false,WasRight=false,WasSpace=false,WasHeal=false,WasSpecial=false,WasRun=false;
 bool WasMode[4]={false,false,false,false};
 bool TouchDown[10]={}; FVector2D TouchStart[10],TouchPrev[10]; int32 TouchRole[10]={}; float PinchDistance=0;

private:
 enum class EPingSource : uint8 { None, Pointer, Key, Trigger, Touch, Button };
 EPingSource PingSource=EPingSource::None;
 EBMStretchNative::FPointerDriver PingDriver;
 TWeakObjectPtr<AEBMCharacter> PressedHero;
 int32 PingFinger=INDEX_NONE;
 FVector2D PingPoint=FVector2D::ZeroVector;
 FVector2D PreviousCursor=FVector2D::ZeroVector;
 bool bWaitForRelease=false;
 void ReadLocationPing(AEBMCharacter& Hero,float Dt,bool bHasMouse,FVector2D Cursor,
                       bool bMouse,bool bOtherAction,int32 W,int32 H);
 void ResetLocationPing();
};
UCLASS()
class ELASTICBANDMANV2_API AEBMHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class ELASTICBANDMANV2_API AEBMGameMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AEBMGameMode();
 virtual void StartPlay() override;
};
