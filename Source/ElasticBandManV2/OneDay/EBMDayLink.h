#pragma once
#include "CoreMinimal.h"

class AEBMDayNightCycle;
class ULevel;

namespace EBMOneDay
{
// A small observer for the original clock. It stores no time of day,
// sky, season or light ownership. There is no additional ticking actor.
struct FLink;
struct FUpdates
{
    TMap<TWeakObjectPtr<ULevel>,bool> Levels;
};
// Non-null only for the synchronous district refresh. A direct RefreshRooms
// still performs the original full scan.
const FUpdates* Changes(const TSharedPtr<FLink>& Observer);
void Attach(AEBMDayNightCycle& Cycle,TSharedPtr<FLink>& Observer);
bool Unique(AEBMDayNightCycle& Cycle);
void Waiting(const TSharedPtr<FLink>& Observer);
void Ready(const TSharedPtr<FLink>& Observer);
void Remove(TSharedPtr<FLink>& Observer);
}
