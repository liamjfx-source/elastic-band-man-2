#pragma once
#include "CoreMinimal.h"
#include "../EBMCombat.h"

class AEBMCharacter;
class AEBMNode;

namespace EBMKit
{
enum class EType : uint8 { Impact, Chemical, Electrical, Heat, Cold };
enum class ELauncher : uint8 { Standard, Kite, Hammer, Shuttle };

struct FStats
{
    ELauncher Launcher=ELauncher::Standard;
    int32 Power=0,Accuracy=0,Critical=0,Speed=0;
    int32 Guard=0,Chemical=0,Electrical=0,Heat=0,Cold=0;
    int32 Effective=0;
    double Interval(double Native,bool Special) const;
    EBMCombat::Strike Roll(int32 Level,int32 Defence,int32 Remaining,
        int32 ToHit,int32 ToCrit,int32 Damage,bool Special) const;
    int32 Protect(int32 Incoming,EType Type) const;
};

FStats Worn(const AEBMCharacter& Hero);
EType Contact(const AEBMNode& Attacker);
EType Exposure(const FString& Cause);
}

