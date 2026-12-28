#pragma once

#include "AlpineRun.h"

// Six repeatable, unaccelerated samples inside a paid service. All jumps are
// outside timed intervals. The clock starts 2.5 s before the first doors close,
// matching Tools/Alpine/rail_replay.cpp and the Blender reference frames.
namespace R48RunProfile
{
struct Window
{
    const char* stem;
    double begin;
    int stop,view;
    double yaw,pitch;
};
constexpr Window Cases[]={
    {"01-Bridge",308.,0,2,20.,6.},
    {"02-Tunnel",615.,1,3,0.,0.},
    {"03-Spruce",671.,1,1,0.,4.},
    {"04-Woodland",686.5,1,2,-43.,12.},
    {"05-Side",1460.,3,2,38.,-5.},
    {"06-Ridge",1700.,4,0,21.,9.}
};
constexpr int Count=static_cast<int>(sizeof Cases/sizeof Cases[0]);
constexpr double Duration=8.;

struct Run
{
    bool enabled=false,recording=false,failed=false,complete=false;
    int index=-1;
    double position=0.,sampled=0.,last=0.,startCm=0.;
    std::vector<int> microseconds;

    bool prepare(EBMAlpine::Service& train,int next)
    {
        if (failed || recording || next!=index+1 || next>=Count ||
            !train.riding() || train.boardedAt()!=0 || train.target()!=5 ||
            (index>=0 && !complete)) return false;
        if (!next)
        {
            if (!train.doorsOpen() || train.station()!=0 || train.remaining()<2.5) return false;
            train.advance(train.remaining()-2.5);
        }
        const Window& item=Cases[next];
        if (item.begin<=position) return false;
        train.advance(item.begin-position);
        position=item.begin;
        index=next;
        sampled=0.;
        complete=false;
        startCm=train.distance();
        microseconds.clear();
        microseconds.reserve(8192);
        return inSection(train);
    }

    bool inSection(const EBMAlpine::Service& train) const
    {
        return index>=0 && index<Count && train.riding() && train.target()==5 &&
               train.velocity()>0. && !train.door() && train.station()==Cases[index].stop &&
               train.arrivals()==static_cast<unsigned>(Cases[index].stop);
    }

    bool start(double now)
    {
        if (failed || complete || recording || index<0 || !std::isfinite(now)) return false;
        last=now;
        recording=true;
        return true;
    }

    void tick(EBMAlpine::Service& train,double gameDelta,double now)
    {
        if (!recording) return;
        const double interval=now-last;
        if (!std::isfinite(gameDelta) || gameDelta<=0. || !std::isfinite(interval) ||
            interval<.0000005 || interval>30. || microseconds.size()>=65536 || !inSection(train))
        {
            failed=true;
            recording=false;
            return;
        }
        last=now;
        microseconds.push_back(static_cast<int>(std::round(interval*1.e6)));
        const double delta=std::min(gameDelta,Duration-sampled);
        train.advance(delta);
        sampled+=delta;
        position=Cases[index].begin+sampled;
        if (!inSection(train)) failed=true;
        if (sampled>=Duration-1.e-9)
        {
            // A stalled process, empty sequence or stationary screenshot is
            // not a ride sample. Interior and chase follow the same motion.
            const double metres=(train.distance()-startCm)*.01;
            if (microseconds.size()<16 || metres<40. || metres>42.) failed=true;
            complete=!failed;
        }
        if (failed || complete) recording=false;
    }

    bool summit(EBMAlpine::Service& train) const
    {
        if (failed || !complete || index!=Count-1 || !inSection(train)) return false;
        train.advance(train.secondsToNextOpen()+.001);
        return train.station()==5 && train.arrivals()==5 && train.requestedExit() &&
               train.velocity()==0. && train.doorsOpen();
    }
};
}
