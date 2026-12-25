#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMThreadShop.generated.h"

class AEBMCharacter;
class UStaticMesh;
class UStaticMeshComponent;
namespace EBMThread {struct FDresser;}

// Garments are children of this character only. No copied body, collision,
// pose writes, skin slots, input consumption or alternate inventory.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMThreadShop final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Models;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
    TSharedPtr<EBMThread::FDresser> State;
    void Hide();
public:
    UEBMThreadShop();
    static void Install(AEBMCharacter& Hero);
    static UEBMThreadShop* Find(AEBMCharacter& Hero);
    bool TryOn(AEBMCharacter& Hero,int32 Item);
    void CancelPreview();
    virtual void TickComponent(float Delta,ELevelTick Group,FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};

