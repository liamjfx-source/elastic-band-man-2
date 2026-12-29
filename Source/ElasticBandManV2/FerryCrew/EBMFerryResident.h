#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EBMFerryResident.generated.h"

class UStaticMeshComponent;

// Cosmetic body for an existing FStreet slot. Nothing here can start or
// finish an errand, move a station, change a save, or create a second NPC.
UCLASS(Transient, NotPlaceable)
class AEBMFerryResident final : public AActor
{
    GENERATED_BODY()
public:
    AEBMFerryResident();
    bool Dress(int32 Person);
    void Observe(FVector Facing, double Range, bool bStarted, bool bFinished);
    virtual void Tick(float DeltaSeconds) override;

private:
    void Present();
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> DressParts;
    int32 CrewIndex = INDEX_NONE;
    bool bAware = false;
    bool bClose = false;
    bool bAsked = false;
    bool bFriend = false;
    bool bWorking = false;
    double TurnYaw = 0.;
    double PoseSeconds = 0.;
    double Salute = -10.;
    double Answer = -10.;
    double Thanks = -10.;
};

