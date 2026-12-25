#pragma once

#include "AlpineRun.h"

// Normal-speed passenger test only. Observe the existing service without
// advancing it. Subtract the remaining terminal dwell from each clock.
// A separate distance-based reference checks the 33 minute game timetable.
namespace EBMRailTimetable
{
enum class Verdict { Waiting, Running, Arrival, Failure };
struct Audit
{
    bool enabled=false,active=false;
    int legs=0,frames=0;
    double elapsed=0.,wall=0.,start=0.,last=0.,position=0.,peak=0.,expected=0.;

    static double due(const EBMAlpine::Line& track,int n)
    {
        if(!track.ready || n<1 || n>10)return -1.;
        const int stop=n<=5?n:10-n;
        const double distance=std::abs(track.stop[stop]-track.stop[n<=5?0:5]);
        const double full=track.stop[5]-track.stop[0];
        const int section=1+(n-1)%5;
        // 33 min less four 15 s calls and five 12 s ramps plus two
        // 1.6 s door movements per leg leaves 1,844 s of constant-speed
        // distance divided proportionally between measured stop positions.
        return distance/full*1844.+section*15.2+(section-1)*15.;
    }

    bool arm(const EBMAlpine::Service& train,double now)
    {
        if(train.pace()!=EBMAlpine::Pace::Timetable || !enabled || active || (legs!=0 && legs!=5) || !train.riding() || !train.doorsOpen() ||
           train.station()!=legs || train.target()!=5-legs || train.remaining()<=0. ||
           !std::isfinite(now) || train.arrivals()!=static_cast<std::uint64_t>(legs))return false;
        active=true;
        elapsed=-train.remaining();
        start=now+train.remaining();
        last=now;
        frames=0;
        peak=0.;
        position=train.distance();
        return true;
    }

    Verdict tick(const EBMAlpine::Service& train,const EBMAlpine::Line& track,double dt,double now)
    {
        using namespace EBMAlpine;
        if(!enabled || !active)return Verdict::Waiting;
        if(train.pace()!=Pace::Timetable || !track.ready || !std::isfinite(dt) || dt<=0. || dt>.5 || !std::isfinite(now) ||
           now<last || !train.riding() || legs>=10 || (train.door()>.0001 &&
           std::abs(train.velocity())>.001))return Verdict::Failure;
        ++frames;
        elapsed+=dt;
        wall=now-start;
        last=now;
        const double speed=std::abs(train.velocity());
        const double limit=legs<5?Schedule::MaxUp:Schedule::MaxDown;
        const double moved=(train.distance()-position)*(legs<5?1.:-1.);
        position=train.distance();
        if(!std::isfinite(wall) || !std::isfinite(position) || !std::isfinite(speed) || std::abs(wall-elapsed)>2.+.025*std::max(elapsed,0.) ||
           speed>limit+.01 || moved<-.01 || moved>limit*dt+.01)return Verdict::Failure;
        if(speed>peak)peak=speed;
        expected=due(track,legs+1);
        if(elapsed>expected+.51)return Verdict::Failure;
        if(train.arrivals()==static_cast<std::uint64_t>(legs))return Verdict::Running;
        const int stop=legs<5?legs+1:9-legs;
        if(train.arrivals()!=static_cast<std::uint64_t>(legs+1) || !train.doorsOpen() ||
           train.station()!=stop || speed>.001 || peak<500. || std::abs(position-track.stop[stop])>.05 ||
           elapsed<expected-.001 || elapsed>expected+dt+.001)return Verdict::Failure;
        ++legs;
        if(legs%5==0)active=false;
        return Verdict::Arrival;
    }
};
} // namespace EBMRailTimetable
