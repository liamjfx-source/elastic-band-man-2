#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMNightRoute.generated.h"

class AEBMCharacter;
namespace EBMNight {struct FSignals;}

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMNightRoute final : public UActorComponent
{
    GENERATED_BODY()
    TSharedPtr<EBMNight::FSignals> Signals;
    FDelegateHandle Receipt;
    void Arrived(AEBMCharacter& H,FName From,FName To,int32 Fare);
public:
    UEBMNightRoute();
    bool Visible(int32 Index) const;
    static void Install(AEBMCharacter& H);
    void TickComponent(float Dt,ELevelTick Phase,FActorComponentTickFunction* F) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

