// A passenger can choose a clear view without abandoning or extending a
// ticket. Distances use the survey origin, including the lower headshunt.
#pragma once
#include "RailCamera.h"
#include "RailPlatforms.h"

namespace EBMRailVista
{
using namespace EBMAlpine;

inline constexpr Position Summit{-703000.,274500.,167706.}; // fitted swisstopo mesh
inline constexpr double Dip=4., Field=44.;
struct Section
{
    int lower;
    double begin,end;
    constexpr double entry(int way) const {return way>0?begin:end;}
    constexpr double exit(int way) const {return way>0?end:begin;}
    constexpr bool contains(double d) const {return d>=begin && d<=end;}
};
// Both coach ends must be outside the covered section and both seats
// must see the summit through a clear pane throughout the interval.
inline constexpr Section Views[]={{2,534000.,552000.},{3,664000.,689000.}};
inline constexpr int Count=static_cast<int>(sizeof(Views)/sizeof(Views[0]));

inline Position eye(const Line& line,double distance,EBMRailPlatforms::PassengerCar car,bool occupied)
{
    const auto frame=car.frame(line,distance);
    const auto side=car.second?-1.:1.;
    return EBMRailMotion::Basis(frame).world(EBMRailCamera::Head::window(side,occupied));
}

enum class Action : std::uint8_t {None,Seek,Watch,Return};
struct Offer
{
    int index=-1;
    Action action=Action::None;
    bool matches(Offer other) const {return action==other.action && index==other.index;}
};
inline bool watching(const Service& train,int index)
{
    return index>=0 && index<Count && train.riding() && train.phase()==Phase::Moving &&
           Views[index].contains(train.distance());
}

inline Offer offer(const Service& train,const Line& line,int active)
{
    if(watching(train,active))return {active,Action::Return};
    if(active!=-1 || !line.ready || !train.ready() || !train.riding() ||
       train.station()==train.target() || train.held())return {};
    // Use the same obstruction and door reversal checks as Next Stop.
    auto check=train;
    if(check.nextCall()!=Result::Accepted)return {};
    const int way=train.way();
    const double d=train.distance();
    for(int n=0;n<Count;++n)
    {
        const int i=way>0?n:Count-1-n;
        const auto& span=Views[i];
        if(line.stop[span.lower]>=span.begin || line.stop[span.lower+1]<=span.end ||
           (line.stop[train.target()]-span.exit(way))*way<=0.)continue;
        const double left=(span.exit(way)-d)*way;
        if(left<0.)continue;
        // Briefly suppress the button before a change of meaning. A click
        // on a live view must never silently fast-forward to the next one.
        if(left<1100.)return {};
        return {i,span.contains(d)?Action::Watch:Action::Seek};
    }
    return {};
}

// Single-player opt-in. Find the first instant at the requested location
// by replaying the real service on a copy. This preserves door phases,
// arrival counts, the paid destination and the normal cancellation rules.
// The held destination bounds the monotone search even on a downhill ride.
inline bool apply(Service& train,const Line& line,int& active,Offer requested)
{
    if(requested.action==Action::None || !requested.matches(offer(train,line,active)))return false;
    if(requested.action==Action::Return)
    {
        active=-1;
        return true;
    }
    if(requested.action==Action::Seek)
    {
        const int way=train.way();
        const double goal=Views[requested.index].entry(way);
        double lo=0.,hi=2.*(Schedule::Turn+Schedule::Target);
        for(int n=0;n<44;++n)
        {
            auto sample=train;
            sample.advance((lo+hi)*.5);
            if((sample.distance()-goal)*way<0.)lo=(lo+hi)*.5;
            else hi=(lo+hi)*.5;
        }
        auto arrived=train;
        arrived.advance(hi);
        if(!watching(arrived,requested.index) || std::abs(arrived.distance()-goal)>.001 ||
           arrived.station()!=Views[requested.index].lower+(way<0?1:0) ||
           arrived.way()!=way || arrived.velocity()*way<=0. || arrived.door()!=0. ||
           arrived.target()!=train.target() || arrived.boardedAt()!=train.boardedAt())return false;
        train=arrived;
    }
    if(!watching(train,requested.index))return false;
    active=requested.index;
    return true;
}
} // namespace EBMRailVista
