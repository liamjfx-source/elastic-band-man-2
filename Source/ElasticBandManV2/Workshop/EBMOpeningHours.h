#pragma once
#include "../Environment/EBMDayNightCycle.h"
#include "../Environment/EBMDayNightRules.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace EBMLocalTime
{
struct FReading
{
    int32 Minutes=0;
    bool bAvailable=false;
    bool bFromSky=false;
    bool Open(int32 From,int32 Until) const
    {
        if(!bAvailable || From<0 || From>=1440 || Until<0 || Until>1440 || From==Until) return false;
        return From<Until ? Minutes>=From && Minutes<Until : Minutes>=From || Minutes<Until;
    }
    FString Face() const
    {
        return bAvailable?FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60):FString(TEXT("--:--"));
    }
};

// Read the real sky, including any freeze or time change. In a map with no
// cycle actor, use its existing default noon epoch and 60-minute day rule.
inline FReading Read(UWorld* W)
{
    if(!W || !IsInGameThread()) return {};
    AEBMDayNightCycle* Found=nullptr;
    for(TActorIterator<AEBMDayNightCycle> I(W);I;++I)
    {
        if(Found) return {};
        Found=*I;
    }
    const double H=Found?Found->GetHour():EBMDayNight::Clock(12.,W->GetRealTimeSeconds());
    if(!FMath::IsFinite(H)) return {};
    return {FMath::Clamp(FMath::FloorToInt(EBMDayNight::Wrap(H)*60.),0,1439),true,Found!=nullptr};
}
}

