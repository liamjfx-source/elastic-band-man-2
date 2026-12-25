#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMFirePractice.generated.h"

class APawn;
class APlayerController;
class UTextRenderComponent;

// Only the private level adapter knows which vendor graph exposes these operations.
UENUM(BlueprintType)
enum class EEBMPracticeAction : uint8
{
    Take, Unpin, BeginSpray, EndSpray, HangUp
};

USTRUCT(BlueprintType)
struct FEBMPracticeReading
{
    GENERATED_BODY()

    // bBound certifies the exact bottle, its interactor and a live target sample.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bBound=false;

    // The private host owns menu, locomotion and interaction eligibility.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bCanPractice=false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    TObjectPtr<APawn> Holder=nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bOnRack=false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bPinOut=false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bSpraying=false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bTargetLit=false;

    // True only on an extinguish attributed to this cylinder by the training target.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    bool bOutByThisBottle=false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    FVector Nozzle=FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    FVector JetDirection=FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Practice")
    FVector TargetSpot=FVector::ZeroVector;
};

// Place the private child at the rack socket. It never spawns or edits the equipment.
UCLASS(Abstract, Blueprintable)
class AEBMFirePractice : public AActor
{
    GENERATED_BODY()
public:
    AEBMFirePractice();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    // Optional handoff inside BuildingInteractPressed. No independent key bindings.
    static bool Route(APlayerController& Player);

protected:
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Practice")
    TObjectPtr<AActor> Bottle=nullptr;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Practice")
    TObjectPtr<AActor> PracticeTarget=nullptr;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Practice")
    TObjectPtr<AActor> Bracket=nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Practice")
    TObjectPtr<UTextRenderComponent> Board=nullptr;

    UFUNCTION(BlueprintImplementableEvent, Category="Practice")
    FEBMPracticeReading ReadSet(APawn* Visitor) const;

    // Return true only when the vendor accepted the request. EndSpray must be idempotent.
    UFUNCTION(BlueprintImplementableEvent, Category="Practice")
    bool RequestSet(APawn* Visitor, EEBMPracticeAction Action);

private:
    bool Available(const APawn& Hero) const;
    bool FacingRack(APlayerController& PC, APawn& Hero) const;
    bool OnTarget(const FEBMPracticeReading& Now, APawn& Hero) const;
    bool Press(APlayerController& PC, APawn& Hero, const FEBMPracticeReading& Now);
    void UpdateLesson(const FEBMPracticeReading& Now, APawn& Hero, bool Aimed, float DeltaSeconds);
    void Caption(const FString& NewText);
    void StopFlow();
    void Forget();

    TWeakObjectPtr<APawn> SessionPawn;
    TWeakObjectPtr<APawn> Sprayer;
    bool bEnabled=false;
    bool bRoute=false;
    bool bReadyOnRack=false;
    bool bCarried=false;
    bool bRemovedPin=false;
    bool bHadStream=false;
    bool bLastLit=false;
    bool bOut=false;
    bool bPendingStop=false;
    float StreamSeconds=0;
    float ThanksRemaining=0;
    FString LastCaption;
};
