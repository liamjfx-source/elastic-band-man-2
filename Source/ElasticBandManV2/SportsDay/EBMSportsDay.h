#pragma once
#include "CoreMinimal.h"

class ACharacter;
class AEBMCharacter;
class USkeletalMeshComponent;
namespace EBMBook {struct FContext;}
namespace EBMCoilReach {struct FFrame;}

namespace EBMSportsDay
{
inline constexpr const TCHAR* Desk=TEXT("sportsday");
bool Enabled();
bool Member(const FString& Id);
bool Open(const EBMBook::FContext& C);
bool Admit(const EBMBook::FContext& C,const FString& Id);
bool OnFoot(AEBMCharacter& H);
bool MayEquip(AEBMCharacter& H,const FString& Id);

// The existing movement component and the game-thread pose proxy call these.
// Neither the book nor a second tick owns player movement.
bool Roll(ACharacter* Actor,const FVector& Push,float& Cap,float& Friction,float& Brake);
bool Lift(ACharacter* Actor,const FVector& Push,float DeltaTime,double& SpeedZ);
void Capture(USkeletalMeshComponent* Body,bool bGrounded,bool bHands,EBMCoilReach::FFrame& Out);
}
