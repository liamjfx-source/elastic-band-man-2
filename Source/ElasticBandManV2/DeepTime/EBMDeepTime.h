#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMDeepTime.generated.h"

class AEBMCharacter;
class AEBMNode;
class UStaticMesh;
namespace EBMDig {struct FPlots;}

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMDeepTime final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Library;
    TSharedPtr<EBMDig::FPlots> Plots;
public:
    UEBMDeepTime();
    static void Install(AEBMCharacter& Hero);
    static bool Act(AEBMCharacter& Hero);
    AEBMNode* Marker(int32 Id) const;
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* F) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
