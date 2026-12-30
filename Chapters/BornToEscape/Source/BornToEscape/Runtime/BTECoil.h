#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Pawn.h"
#include "BTECoil.generated.h"

class UAnimSequence;
class USkeletalMeshComponent;
struct FBTEPoseChannel;
struct FBTESample;
namespace bte { struct Blocking; }

// The chapter owns a root at the soles, never a second physics or movement authority.
UCLASS()
class BORNTOESCAPE_API ABTECoil final : public APawn
{
    GENERATED_BODY()
public:
    ABTECoil();
    UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Coil;
    bool BindApprovedRig(FString& Error);
    void Stage(const bte::Blocking& Beat,const FVector& Camera,float Delta);
};

UCLASS(Transient)
class BORNTOESCAPE_API UBTECoilAnim final : public UAnimInstance
{
    GENERATED_BODY()
public:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
private:
    friend class ABTECoil;
    friend struct FBTESample;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<UAnimSequence>> Clips;
    TSharedPtr<FBTEPoseChannel> Channel;
    FName Current, Previous;
    float Clock=0, PreviousTime=0, Amount=1;
};
