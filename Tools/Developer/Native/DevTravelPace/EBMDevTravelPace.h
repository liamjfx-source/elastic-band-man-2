#pragma once
#include "EBMDevAtlas.h"
#include "EBMDevTravelPaceRules.h"
// Local, per-world, ephemeral developer travel pace. No save/network/global clock changes.
struct FEBMDevTravelPace
{
    static inline TWeakObjectPtr<UWorld> Owner;
    static inline int32 Index=0;
    static inline bool bChosen=false;
    static void Sync(UWorld* W)
    {
        if(Owner.Get()!=W){Owner=W;Index=0;bChosen=false;}
    }
    static int32 Rate(UWorld* W)
    {
        if(!FEBMDevAtlas::Enabled(W))return 1;
        Sync(W);return EBMTravelPaceRules::Rate(Index);
    }
    static bool HasChoice(UWorld* W)
    {
        if(!FEBMDevAtlas::Enabled(W))return false;
        Sync(W);return bChosen;
    }
    static void Cycle(UWorld* W)
    {
        if(!FEBMDevAtlas::Enabled(W))return;
        Sync(W);Index=EBMTravelPaceRules::Next(Index);bChosen=true;
    }
};
