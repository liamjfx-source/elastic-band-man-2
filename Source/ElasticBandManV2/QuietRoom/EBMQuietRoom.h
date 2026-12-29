#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMQuietRoom.generated.h"

class AEBMCharacter;
namespace EBMQuiet { struct FRoom; }

UCLASS()
class UEBMQuietRoom final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    TSharedPtr<EBMQuiet::FRoom> State;
public:
    static bool Listed(AEBMCharacter& Hero);
    static EBMQuiet::FRoom* For(AEBMCharacter& Hero);
    bool ShouldCreateSubsystem(UObject* Outer) const override;
    void Initialize(FSubsystemCollectionBase& Collection) override;
    void Deinitialize() override;
    void Tick(float Dt) override;
    TStatId GetStatId() const override;
};

