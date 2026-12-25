#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMMeadowGolf.generated.h"

class AEBMCharacter;
class APlayerController;
class USkeletalMeshComponent;
class USkeletalMesh;
class UStaticMeshComponent;
class USphereComponent;
class UTextRenderComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMMeadow {struct FRound;}

USTRUCT(BlueprintType)
struct FEBMMeadowLane
{
    GENERATED_BODY()
    // The origins of these two local markers are the actual tee and cup.
    UPROPERTY(EditInstanceOnly, Category="Meadow")
    TObjectPtr<AActor> Tee=nullptr;
    UPROPERTY(EditInstanceOnly, Category="Meadow")
    TObjectPtr<AActor> Cup=nullptr;
    // Only the individual existing flag can be ignored by a ball trace.
    UPROPERTY(EditInstanceOnly, Category="Meadow")
    TObjectPtr<AActor> Pin=nullptr;
    // Tight, individual bunker meshes or private nonblocking sand volumes.
    UPROPERTY(EditInstanceOnly, Category="Meadow")
    TArray<TObjectPtr<AActor>> Sand;
};

UCLASS()
class AEBMMeadowGolf final : public AActor
{
    GENERATED_BODY()

    UPROPERTY(EditInstanceOnly, Category="Meadow")
    TArray<FEBMMeadowLane> Holes;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Ball;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Cup;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Stick;
    UPROPERTY(Transient)
    TObjectPtr<USphereComponent> Touch;
    UPROPERTY(Transient)
    TObjectPtr<UTextRenderComponent> Guide;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Wake;
    TSharedPtr<EBMMeadow::FRound> Round;
    TWeakObjectPtr<USkeletalMesh> BoundBody;

    void Clear();
    void Display(AEBMCharacter& H,bool Ready);
    void Step(AEBMCharacter& H,float Dt);
    UStaticMeshComponent* AddPart(const TCHAR* Name);
public:
    AEBMMeadowGolf();
    void BeginPlay() override;
    void Tick(float Dt) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;

    static AEBMMeadowGolf* Find(AEBMCharacter& H);
    static AEBMMeadowGolf* Prompt(APlayerController& PC);
    static bool Use(APlayerController& PC,AActor* Target=nullptr);
    static void Capture(USkeletalMeshComponent* Body,bool Free,EBMCoilReach::FFrame& Frame);
    FVector Anchor() const;
    const TCHAR* Verb() const;
    EBMMeadow::FRound* Card(AEBMCharacter& H) const;
};
