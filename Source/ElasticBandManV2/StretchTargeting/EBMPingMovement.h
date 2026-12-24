#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EBMStretchTargetNative.h"
#include "EBMPingMovement.generated.h"

// Specialisation of the character's single movement component for the public
// game. A downstream build with an aimed flight owner should reuse its owner.
UCLASS()
class ELASTICBANDMANV2_API UEBMPingMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    bool BeginPing(const EBMStretchNative::FPreview& CheckedPlan);
    void InterruptPing();
    bool InPing() const;
    const EBMStretchNative::FPreview& Destination() const { return Flight; }

protected:
    virtual void PhysCustom(float DeltaSeconds,int32 Iterations) override;
    virtual void OnMovementModeChanged(EMovementMode PreviousMode,uint8 PreviousCustomMode) override;

private:
    static constexpr uint8 PingMode=1;
    EBMStretchNative::FPreview Flight;
    double Elapsed=0;
    int32 NextSegment=1;
};
