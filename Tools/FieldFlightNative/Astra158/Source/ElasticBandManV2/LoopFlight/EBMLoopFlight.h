#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMLoopFlight.generated.h"

class AEBMCharacter;
class USplineMeshComponent;
class UStaticMesh;
namespace EBMKit { enum class ELauncher : uint8; }
namespace EBMCombat { struct Strike; }
namespace EBMLoopFlight { struct FShot; }

// A single transient local drawing of an already resolved strike.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMLoopFlight final : public UActorComponent
{
    GENERATED_BODY()

    UPROPERTY(Transient) TArray<TObjectPtr<USplineMeshComponent>> Pieces;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UStaticMesh>> Strips;
    TSharedPtr<EBMLoopFlight::FShot> Drawing;
    bool Prepare(AEBMCharacter& Hero,UStaticMesh* Mesh,int32 Count);
    void Clear();
public:
    UEBMLoopFlight();
    static bool Accepted(AEBMCharacter& Hero,const EBMCombat::Strike& Result,EBMKit::ELauncher Style);
    static void Cancel(AEBMCharacter& Hero);
    virtual void TickComponent(float Seconds,ELevelTick Group,FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
};
