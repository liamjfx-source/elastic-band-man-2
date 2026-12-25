#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EBMTrailFriends.generated.h"

class AEBMCharacter;
class AEBMNode;
class UStaticMesh;
namespace EBMTrail {struct FGuide;}

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMTrailFriends final : public UActorComponent
{
    GENERATED_BODY()
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Shapes;
    TSharedPtr<EBMTrail::FGuide> Guide;
public:
    UEBMTrailFriends();
    using FOnFoot=bool(*)(AEBMCharacter&);
    static void Install(AEBMCharacter& Hero,FOnFoot Check);
    FOnFoot OnFoot=nullptr;
    bool Ready(int32 Pet) const;
    bool PointsAt(int32 Pet,const AEBMNode* Node) const;
    FString Clue() const;
    void TickComponent(float Dt,ELevelTick How,FActorComponentTickFunction* Tick) override;
    void EndPlay(const EEndPlayReason::Type End) override;
};

