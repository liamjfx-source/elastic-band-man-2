#pragma once

#include "AlpineRun.h"

namespace EBMRailJourneys
{
inline constexpr int TripCount=EBMAlpine::NumStations*(EBMAlpine::NumStations-1);
inline constexpr int Budget=(TripCount+2)*EBMAlpine::Service::Ticket;
// Euler tour of the complete directed six-station graph. Every trip starts
// at the previous destination. There is no teleport of an unboarded rider.
inline constexpr std::array<int,TripCount+1> Tour={{
    0,2,0,3,0,4,0,5,0,1,
    3,1,4,1,5,1,2,4,2,5,
    2,3,5,3,4,5,4,3,2,1,0
}};
constexpr bool verified()
{
    bool seen[EBMAlpine::NumStations][EBMAlpine::NumStations]{};
    for(int i=0;i<TripCount;++i)
    {
        const int a=Tour[i],b=Tour[i+1];
        if(a<0 || b<0 || a>=EBMAlpine::NumStations || b>=EBMAlpine::NumStations ||
           a==b || seen[a][b])return false;
        seen[a][b]=true;
    }
    return Tour.front()==0 && Tour.back()==0;
}
static_assert(verified(),"Every ordered ticket must be exercised exactly once");
} // namespace EBMRailJourneys
