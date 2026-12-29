#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EBMTugGate.generated.h"

class AEBMCharacter;
namespace EBMTug
{
    struct FStand;
    inline constexpr int32 Cord=-4; // #153 loose band -1, river -2/-3, wheels >=0
}

// One disposable lesson per local world. A profile records only the earned pin.
UCLASS()
class ELASTICBANDMANV2_API UEBMTugGate final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    TSharedPtr<EBMTug::FStand> Stand;
public:
    static bool Enabled();
    static UEBMTugGate* Find(AEBMCharacter& H);
    virtual void Tick(float Seconds) override;
    virtual TStatId GetStatId() const override;
    virtual void Deinitialize() override;

    bool Placed(AEBMCharacter& H) const;
    bool Raised(AEBMCharacter& H) const;
    FString Place(AEBMCharacter& H);
    FString Pack(AEBMCharacter& H);

    // Hand owns selection, line of sight, extension, pull and release.
    bool Offer(AEBMCharacter& H,AActor*& Fixture,FVector& Point) const;
    bool Pull(AEBMCharacter& H,AActor* Fixture,const FVector& From,const FVector& To,double Alpha);
};

