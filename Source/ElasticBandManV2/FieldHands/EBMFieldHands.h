#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMFieldHands.generated.h"

class AEBMCharacter;
class AEBMNode;
class USkeletalMeshComponent;
class UStaticMeshComponent;
namespace EBMCoilReach {struct FFrame;}
namespace EBMFieldHands {struct FGesture;}

// Only accepts a visual receipt. No inventory, interaction, input, tracing
// for gameplay, animation ownership or motion is delegated to this component.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMFieldHands final : public UActorComponent
{
    GENERATED_BODY()
    TSharedPtr<EBMFieldHands::FGesture> Active;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Prop;

    void Clear();
    void Accept(AEBMCharacter& H,const AEBMNode* Node,bool Bench);
public:
    UEBMFieldHands();
    static void Worked(AEBMCharacter& H,const AEBMNode& Node);
    static void Crafted(AEBMCharacter& H);
    static void Cancel(AEBMCharacter& H);
    static bool Capture(USkeletalMeshComponent* Mesh,bool Available,EBMCoilReach::FFrame& Out);
    void TickComponent(float Dt,ELevelTick Mode,FActorComponentTickFunction* Function) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

