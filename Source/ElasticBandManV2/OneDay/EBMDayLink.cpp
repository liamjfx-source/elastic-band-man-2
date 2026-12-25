#include "EBMDayLink.h"
#include "../Environment/EBMDayNightCycle.h"
#include "../EBMWoodlandGameMode.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#if __has_include("../Seasons/EBMSeasonWeather.h")
#include "../Seasons/EBMSeasonWeather.h"
#endif

namespace EBMOneDay
{
bool Unique(AEBMDayNightCycle& Cycle)
{
    auto* W=Cycle.GetWorld();
    if(!W || W->bIsTearingDown) return false;
    int32 Count=0;
    for(TActorIterator<AEBMDayNightCycle> It(W);It;++It)
        if(IsValid(*It) && !It->IsActorBeingDestroyed()) ++Count;
    if(Count!=1)
        UE_LOG(LogTemp,Warning,TEXT("EBM_DAY_LINK clocks=%d. Keep one persistent daylight actor."),Count);
    return Count==1;
}

struct FLink : TSharedFromThis<FLink>
{
    TWeakObjectPtr<AEBMDayNightCycle> Owner;
    FDelegateHandle Added,Removed;
    FTimerHandle Queue;
    bool bWaiting=false;
    FUpdates Pending,Visiting;
    bool bCheckField=false;
    bool bInitialRetry=true;
    bool bClosed=false;

    void Listen(AEBMDayNightCycle& Cycle)
    {
        Owner=&Cycle;
        Added=FWorldDelegates::LevelAddedToWorld.AddSP(AsShared(),&FLink::Changed,true);
        Removed=FWorldDelegates::LevelRemovedFromWorld.AddSP(AsShared(),&FLink::Changed,false);
    }

    void Close()
    {
        if(bClosed) return;
        bClosed=true;
        FWorldDelegates::LevelAddedToWorld.Remove(Added);
        FWorldDelegates::LevelRemovedFromWorld.Remove(Removed);
        if(auto* C=Owner.Get())
            if(auto* W=C->GetWorld()) W->GetTimerManager().ClearTimer(Queue);
        Owner.Reset();
    }

    void Later()
    {
        auto* C=Owner.Get();
        auto* W=C?C->GetWorld():nullptr;
        if(!W || bClosed || W->bIsTearingDown) return;
        auto& Timers=W->GetTimerManager();
        if(Timers.TimerExists(Queue)) return;
        // Coalesce a stream burst. Never scan the town on a lighting tick.
        Timers.SetTimer(Queue,FTimerDelegate::CreateSP(AsShared(),&FLink::Flush),.65f,false);
    }

    void Changed(ULevel* Level,UWorld* W,bool Loaded)
    {
        auto* C=Owner.Get();
        if(!C || !W || C->GetWorld()!=W || !Level || W->bIsTearingDown || bClosed) return;
        // The final notification wins for a room loaded and unloaded
        // in the same burst. Do not hold an unloaded level in memory.
        Pending.Levels.Add(TWeakObjectPtr<ULevel>(Level),Loaded);
        Later();
    }

    void Flush()
    {
        // StartCycle may schedule a later check or remove us synchronously.
        Queue.Invalidate();
        auto* C=Owner.Get();
        auto* W=C?C->GetWorld():nullptr;
        if(bClosed || !W || W->bIsTearingDown || C->IsActorBeingDestroyed() ||
           !C->HasActorBegunPlay() || !Unique(*C)) return;
        if(bWaiting)
        {
            Pending.Levels.Reset(); // A successful first bind scans all loaded rooms.
            if(!C->IsActorTickEnabled()) C->StartCycle();
            return;
        }
        if(!C->IsActorTickEnabled()) return;
        if(!Pending.Levels.IsEmpty())
        {
            Visiting.Levels=MoveTemp(Pending.Levels);
            C->RefreshRooms();
            Visiting.Levels.Reset();
        }
        if(bClosed || !Owner.IsValid() || !C->IsActorTickEnabled() || !bCheckField) return;
        bCheckField=false;
#if __has_include("../Seasons/EBMSeasonWeather.h")
        // #155 starts its field when the cycle binds. Confirm once after
        // BeginPlay settles, including a late tick registration. A stopped
        // field is never recreated by an ordinary district refresh.
        const bool Requested=UEBMSeasonWeather::Enabled();
        if(Requested && !C->FindComponentByClass<UEBMSeasonWeather>())
            UEBMSeasonWeather::Begin(*C);
        auto* Field=C->FindComponentByClass<UEBMSeasonWeather>();
        const bool Forecast=IsValid(Field) && Field->Running();
        UE_LOG(LogTemp,Display,TEXT("EBM_DAY_LINK sky=1 hour=%.4f seasons_requested=%d weather_running=%d"),
               C->GetHour(),Requested?1:0,Forecast?1:0);
#else
        UE_LOG(LogTemp,Display,TEXT("EBM_DAY_LINK sky=1 hour=%.4f weather_unavailable"),C->GetHour());
#endif
    }
};

const FUpdates* Changes(const TSharedPtr<FLink>& Observer)
{
    if(!Observer || Observer->bClosed || Observer->Visiting.Levels.IsEmpty()) return nullptr;
    return &Observer->Visiting;
}

void Attach(AEBMDayNightCycle& Cycle,TSharedPtr<FLink>& Observer)
{
    auto* W=Cycle.GetWorld();
    if(Observer || !W || W->bIsTearingDown || !W->IsGameWorld() || W->GetNetMode()!=NM_Standalone ||
       !W->GetAuthGameMode<AEBMWoodlandGameMode>() || Cycle.IsActorBeingDestroyed() ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMDynamicDayNight")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("EBMDayLink"))) return;
    Observer=MakeShared<FLink>();
    Observer->Listen(Cycle);
}

void Waiting(const TSharedPtr<FLink>& Observer)
{
    if(!Observer || Observer->bClosed) return;
    Observer->bWaiting=true;
    Observer->bCheckField=false;
    if(!Observer->bInitialRetry) return;
    Observer->bInitialRetry=false;
    Observer->Later();
}

void Ready(const TSharedPtr<FLink>& Observer)
{
    if(!Observer || Observer->bClosed) return;
    Observer->bWaiting=false;
    Observer->bInitialRetry=true;
    Observer->bCheckField=true;
    Observer->Later();
}

void Remove(TSharedPtr<FLink>& Observer)
{
    if(Observer) Observer->Close();
    Observer.Reset();
}
}
