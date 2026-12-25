// Passenger information shared by the HUD, both cab partitions and tests.
#pragma once
#include "AlpineRun.h"

namespace EBMRailBoards
{
using namespace EBMAlpine;

enum class State { AtStop, Closing, Next, Opening, Hold };
struct Board
{
    int station;
    int seconds;
    State state;
    bool operator==(Board other) const
    {
        return station==other.station && seconds==other.seconds && state==other.state;
    }
};
inline Board read(const Service& train)
{
    if (!train.ready()) return {-1,0,State::Hold};
    if (train.held()) return {train.station(),0,State::Hold};
    const auto phase=train.phase();
    if (phase==Phase::Moving)
        return {train.next(),static_cast<int>(std::ceil(train.secondsToNextOpen())),State::Next};
    const auto label=phase==Phase::Opening ? State::Opening :
                     phase==Phase::Closing ? State::Closing : State::AtStop;
    return {train.station(),static_cast<int>(std::ceil(train.remaining())),label};
}

// Time to the first full opening at the ticketed stop. The remaining
// intermediate stops contribute their real dwell, door and leg durations.
// A door hold has no ETA until the platform clears.
inline double untilDestination(const Service& train,const Line& line)
{
    if (!train.ready() || !line.ready || !train.riding()) return -1.;
    if (train.requestedExit()) return 0.;
    if (train.held()) return -1.;
    int station=train.phase()==Phase::Opening?train.station():train.next();
    const int end=train.target();
    const int direction=train.way();
    double estimate=train.secondsToNextOpen();
    // On entry to a terminal the service has already reversed, but the
    // passenger still needs the remaining seconds for those doors to open.
    if ((end-station)*direction<0) return -1.;
    while (station!=end)
    {
        const int next=station+direction;
        const double span=std::abs(line.stop[next]-line.stop[station]);
        const auto leg=Schedule::leg(span,line.stop.back()-line.stop.front(),direction);
        const double dwell=station==0 || station==NumStations-1?Schedule::Turn:Schedule::Dwell;
        estimate+=dwell+2.*Schedule::DoorTime+train.travelSeconds(leg);
        station=next;
    }
    return estimate;
}

// Both ends have a sealed cab wall 14.67 m from the articulation. These
// panels sit on the saloon face, clear of racks, passengers and door leaves.
struct Trim
{
    double x,y,z,depth,width,height;
    std::uint32_t rgb;
};
inline constexpr Trim Panels[]={
    {1466.35,0.,193.5,1.3,84.,219.,0x9eaaa9},
    {1465.20,0.,150.,1.,78.,132.,0x637478},
    {1464.30,0.,174.,.8,56.,64.,0x243645},
    {1463.60,30.,142.,2.2,2.6,24.,0xe0ab52},
    {1464.30,0.,253.,2.8,156.,66.,0xd1d7d3},
    {1462.50,0.,253.,.8,151.,61.,0x0c1924},
    {1461.85,0.,225.,.5,150.,3.,0xe15627},
    {1461.85,-70.,272.,.5,3.,12.,0xe5b245},
};
inline constexpr double TextX=1461., NameZ=245., StatusZ=269.;
} // namespace EBMRailBoards
