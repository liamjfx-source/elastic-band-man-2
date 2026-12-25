#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMGoodTurn.generated.h"

class AActor;
class AEBMCharacter;
class UStaticMesh;
namespace EBMCivic { struct FScene; }

// Only accepts a host after the real service owner's success branch. No
// independent site discovery, input, possession, currency or movement.
UCLASS()
class ELASTICBANDMANV2_API UEBMGoodTurn final : public UTickableWorldSubsystem
{
    GENERATED_BODY()

    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Models;
    TSharedPtr<EBMCivic::FScene> Scene;
    double NextRefresh=0.;
public:
    using FAdmit=bool (*)(const AActor&);
    static void Open(AActor& City,const TArray<FTransform>& Sites,FAdmit Predicate);
    static void Close(AActor& City);
    static bool Drive(AEBMCharacter& Hero,AActor& Car,const FVector& Start,
                      const FVector& HullHalfSize,double StepSeconds,FString& Message);
    static void Redraw(AEBMCharacter& Hero);
    static const EBMCivic::FScene* Board(AEBMCharacter& Hero);
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual TStatId GetStatId() const override;
};

