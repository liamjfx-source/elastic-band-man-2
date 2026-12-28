// Single-player rail trial. Stop a moving, unoccupied train before its
// query-only bodies can sweep through a pedestrian. Not a signalling model.
#pragma once
#include "RailMotion.h"
#include <limits>

namespace EBMRailProtection
{
using namespace EBMAlpine;
constexpr double Free=std::numeric_limits<double>::infinity();
constexpr double Buffer=180., Probe=25., Horizon=2600., Brake=85., Release=68.;
struct Walker
{
    Position centre;
    double radius;
    double halfHeight;
    bool valid() const
    {
        return centre.finite() && std::isfinite(radius) && std::isfinite(halfHeight) &&
            radius>=1. && radius<=150. && halfHeight>=radius && halfHeight<=350.;
    }
};

inline bool conflict(const Line& track,double d,const Walker& person)
{
    // Check each rigid half independently. A single chord between the two
    // ends cuts inside sharp curves. Allow for the upright capsule on grades.
    for (bool front:{true,false})
    {
        const EBMRailMotion::Basis car(track.coach(d,front));
        const Position p=car.local(person.centre);
        const double end=front?p.x:-p.x;
        const double margin=person.radius+20.+std::abs(car.forward.z)*person.halfHeight;
        if (end>=-margin && end<=1730.+margin && std::abs(p.y)<=person.radius+153. &&
            p.z>=-person.halfHeight-18. && p.z<=person.halfHeight+369.) return true;
    }
    return false;
}

inline double clearance(const Line& track,const Service& service,const Walker& person)
{
    if (!track.ready || !service.ready() || !person.valid()) return 0.;
    const double here=service.distance();
    if ((track.at(here)-person.centre).length()>Horizon+3100.) return Free;
    const double length=std::min(Horizon,std::abs(track.stop[service.next()]-here));
    for (double step=0.;;step=std::min(length,step+Probe))
    {
        if (conflict(track,here+step*service.way(),person)) return std::max(0.,step-Probe);
        if (step>=length) break;
    }
    return Free;
}

struct Signal
{
    bool warning=false,stopped=false;
    double speed=0.;
    void reset() {*this={};}

    void update(Service& service,const Line& track,const Walker& person,double dt)
    {
        if (!std::isfinite(dt) || dt<=0. || dt>86400. || !service.ready()) return;
        if (service.riding()) { reset();service.advance(dt);return; }
        double room=clearance(track,service,person);
        // The clearance search is on a 25 cm grid relative to the car.
        // A fresh search can gain one bin even with a stationary walker
        // after a long frame. Hold until the obstruction clears that bin.
        if (stopped && room<=Buffer+Probe) room=std::min(room,Buffer);
        // The actor renews the doorway signal each frame before this check.
        if (room<=Buffer && (service.doorsOpen() || service.phase()==Phase::Closing))
            service.threshold(true);
        // Horizon, stopping distance, nominal speed and acceleration are
        // in track units. Bound travel between probes in those units,
        // including a frame spanning the end of door closure.
        const double rate=service.motionRate();
        if (!warning && room==Free && dt*rate<=.1)
        {
            service.advance(dt);
            speed=std::abs(service.velocity());
            return;
        }
        // Bound the work after a suspended window or debugger pause.
        dt=std::min(dt,1.);
        // Ignore the floating-point remainder of an exact number of
        // substeps. It cannot move the car and must not erase its signal.
        while (dt>1.e-9)
        {
            const double step=std::min(dt,.05/rate);
            const double motion=step*rate;
            dt-=step;
            const double before=service.distance();
            Service full=service;
            full.advance(step);
            const double travel=std::abs(full.distance()-before);
            const double left=std::max(0.,room-Buffer);
            if (travel<1.e-8)
            {
                service=full;
                warning=stopped=room<=Buffer && service.phase()!=Phase::Opening;
                speed=0.;
                continue;
            }
            const double brakeLimit=std::sqrt(2.*Brake*left);
            const double speedCap=warning ? std::min(brakeLimit,speed+Release*motion):brakeLimit;
            const double budget=std::min(left,speedCap*motion);
            if (travel<=budget)
            {
                service=full;
                warning=stopped=false;
                speed=std::abs(service.velocity());
            }
            else
            {
                // Time-scale the same analytic curve rather than assigning a
                // new track position. Never skip a stop, reversal or door.
                double low=0.,high=step;
                if (budget>1.e-6)
                {
                    for (int i=0;i<20;++i)
                    {
                        auto trial=service;
                        const double mid=(low+high)*.5;
                        trial.advance(mid);
                        if (std::abs(trial.distance()-before)<=budget) low=mid;
                        else high=mid;
                    }
                    service.advance(low);
                }
                speed=std::abs(service.distance()-before)/motion;
                warning=true;
                stopped=speed<.01;
            }
            if (dt>1.e-9)
            {
                // Refresh after reversing or crossing a phase boundary. For
                // a fixed walker the remaining room contracts with travel.
                if (service.phase()==Phase::Opening || room==Free)
                    room=clearance(track,service,person);
                else room=std::max(0.,room-std::abs(service.distance()-before));
            }
        }
    }
};
} // namespace EBMRailProtection
