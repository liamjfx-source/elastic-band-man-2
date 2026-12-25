#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "EBMHomeKeys.generated.h"

class AEBMCharacter;
class UBoxComponent;
namespace EBMHomes {struct FHousehold;}

// Place on an approved existing interior floor, facing the room. The box
// covers the private side of its doorway. A real door and a matching key
// are mandatory. This never constructs a building or captures a random door.
UCLASS()
class ELASTICBANDMANV2_API AEBMHomeSite final : public AActor
{
    GENERATED_BODY()
public:
    AEBMHomeSite();
    UPROPERTY(EditInstanceOnly,Category="Home") FName Listing;
    UPROPERTY(EditInstanceOnly,Category="Home") TObjectPtr<AActor> Door;
    UPROPERTY(VisibleAnywhere,Category="Home") TObjectPtr<UBoxComponent> Interior;
    bool Inside(const AEBMCharacter& H) const;
};

UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMHomeKeys final : public UActorComponent
{
    GENERATED_BODY()
    TSharedPtr<EBMHomes::FHousehold> State;
public:
    UEBMHomeKeys();
    static void Install(AEBMCharacter& H);
    static void RegisterEntrance(AActor& Door);
    static bool CanOpen(AEBMCharacter& H,AActor& Door);
    static bool AtBench(AEBMCharacter& H);
    FString Here() const;
    void TickComponent(float Dt,ELevelTick Mode,FActorComponentTickFunction* Function) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
};

