#pragma once
#include "CoreMinimal.h"

class AEBMCharacter;
namespace EBMBook {struct FContext;}

namespace EBMSportsDay
{
inline constexpr const TCHAR* Desk=TEXT("sportsday");
bool Enabled();
bool Member(const FString& Id);
bool Open(const EBMBook::FContext& C);
bool Admit(const EBMBook::FContext& C,const FString& Id);
bool OnFoot(AEBMCharacter& H);
bool ShotUnderway(AEBMCharacter& H);
}
