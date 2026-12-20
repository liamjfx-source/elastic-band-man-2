#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "EBMWorld.generated.h"
class UAnimSequence; class USpringArmComponent; class UCameraComponent; class UStaticMeshComponent; class UPrimitiveComponent;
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
 AEBMCharacter();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Arm;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Proxy;
 UPROPERTY() TObjectPtr<UAnimSequence> WalkClip;
 UPROPERTY() TObjectPtr<UAnimSequence> RunClip;
 UPROPERTY() TObjectPtr<UAnimSequence> IdleClip;
 UPROPERTY() TObjectPtr<UAnimSequence> JumpClip;
 UPROPERTY() TObjectPtr<UAnimSequence> HangClip;
 UPROPERTY() TObjectPtr<UAnimSequence> AttackClip;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ElasticBands;
 TWeakObjectPtr<UPrimitiveComponent> AnchorComponent;
 FVector AnchorLocal=FVector::ZeroVector, GrappleStart=FVector::ZeroVector;
 double RopeRestLength=0, AttackAnimUntil=0, NextTraversalXp=0;
 void CancelGrapple(); void UpdateElasticMotion(float DeltaSeconds); void UpdateCharacterPresentation();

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
 void Notify(const FString& Text); void Select(AEBMNode* Node); void Act(); void Ping(bool bSpecial); void Heal(); void BeginGrapple(const FVector& Point,UPrimitiveComponent* Surface); void EndGrapple(); void ReleaseJump(); void Recover();
};
UCLASS()
class ELASTICBANDMANV2_API AEBMController : public APlayerController {
 GENERATED_BODY()
public:
 virtual void BeginPlay() override; virtual void PlayerTick(float DeltaSeconds) override;
 void ClickAt(float X,float Y); void StartGrab(float X,float Y); void ApplyLook(float X,float Y); void SetMode(int32 Index);
 bool WasMouse=false,WasRight=false,WasSpace=false,WasHeal=false,WasSpecial=false,WasRun=false;
 bool WasMode[4]={false,false,false,false};
 bool TouchDown[10]={}; FVector2D TouchStart[10],TouchPrev[10]; int32 TouchRole[10]={}; float PinchDistance=0;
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
