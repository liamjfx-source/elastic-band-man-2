#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "EBMCoilAnim.generated.h"

class AEBMCharacter;
class UAnimSequence;
class USkinnedMeshComponent;

// Single-player in-place locomotion. Gameplay retains ownership of the capsule.
UCLASS(Transient)
class ELASTICBANDMANV2_API UEBMCoilAnim final : public UAnimInstance
{
    GENERATED_BODY()
public:
    static bool Install(AEBMCharacter& Hero);
    static UEBMCoilAnim* Find(AEBMCharacter& Hero);
    bool Seat(AEBMCharacter& Hero, bool bCoaster, bool& bWasVisible,
              TWeakObjectPtr<USkinnedMeshComponent>& OutSeat);
    void Drive(AEBMCharacter& Hero, float Dt, bool bSki);
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
private:
    friend struct FCoilProxy;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UAnimSequence>> Clips;
    TWeakObjectPtr<USkeletalMeshComponent> Rider;
    FName Current, Previous;
    float Clock=0, PriorClock=0, Blend=1, Seconds=0, LandLeft=0, ReleaseLeft=0;
    float Face[6]={};
    FName FaceKeys[6];
    bool bAir=false, bHook=false, bLaunched=false, bOnCoaster=false;
};
