#pragma once
#include "CoreMinimal.h"
#include "../EBMRecovery.h"

class AEBMCharacter;
namespace EBMJourney {class FChange;}
namespace EBMBook {struct FContext;struct FView;}

namespace EBMTrailCare
{
inline constexpr const TCHAR* Page=TEXT("trailcare");
inline constexpr const TCHAR* SecureId=TEXT("trail.keep");

struct FVisit
{
    int64 Keepsakes=0;
    bool Safe=false;
};

bool Enabled();
FVisit Recover(AEBMCharacter& H,const EBMRecovery::DeathResult& Result);
void Deposit(EBMJourney::FChange& T,int64 Keepsakes);
void Offer(const EBMBook::FContext& C,EBMBook::FView& V);
FString Keep(const EBMBook::FContext& C);
}
