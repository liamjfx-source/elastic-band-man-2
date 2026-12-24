// The Views test advances the ordinary paid service from the first stop to
// the last, dwelling on a fixed set of train and player camera positions.
#pragma once
#include "AlpineRun.h"

namespace EBMRailViews
{
struct Shot
{
    const char* name;
    int station;
    int view;
    double afterDeparture;
    double yaw;
    double pitch;
};
inline constexpr Shot Sequence[]={
    {"01-Zermatt",0,-1,0.,0.,0.},
    {"02-Aisle",0,3,0.,0.,0.},
    {"03-Seat",0,1,0.,0.,0.},
    {"04-Findelbach",1,0,0.,0.,0.},
    {"05-Cover",1,3,55.,0.,0.},
    {"06-Riffelalp",2,1,0.,-10.,7.},
    {"07-Riffelberg",3,2,0.,9.,8.},
    {"08-Rotenboden",4,2,0.,-60.,6.},
    {"09-Ascent",4,0,19.+7./30.,21.,9.},
    {"10-Gornergrat",5,-1,0.,0.,0.}
};
inline constexpr int Count=static_cast<int>(sizeof Sequence/sizeof Sequence[0]);
inline constexpr int camera(int index,bool coil)
{
    return index==2 && coil?4:Sequence[index].view;
}

inline bool advance(EBMAlpine::Service& train,int index)
{
    using namespace EBMAlpine;
    if (index<=0 || index>=Count || train.boardedAt()!=0 || train.target()!=NumStations-1) return false;
    const Shot& next=Sequence[index];
    if (train.station()!=Sequence[index-1].station) return false;
    if (train.station()<next.station) train.advance(train.secondsToNextOpen()+.001);
    if (train.station()!=next.station || !train.doorsOpen() || train.velocity()!=0.) return false;
    if (next.afterDeparture>0.)
        train.advance(train.remaining()+Schedule::DoorTime+next.afterDeparture);
    return train.arrivals()==static_cast<unsigned>(next.station) &&
           (next.afterDeparture>0. ? train.velocity()>0. && train.door()==0. : train.doorsOpen());
}
} // namespace EBMRailViews
