#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMKitePost.generated.h"

class AEBMCharacter;
namespace EBMPost { struct FStreet; }

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMKitePost final : public UActorComponent
{
    GENERATED_BODY()
    TSharedPtr<EBMPost::FStreet> Street;
public:
    UEBMKitePost();
    static void Install(AEBMCharacter& Hero);
    bool Address(int32 Index,FTransform& Door,FTransform& Counter) const;
    bool AtDesk(int32 Index) const;
    void TickComponent(float Dt,ELevelTick Group,FActorComponentTickFunction* Tick) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};
