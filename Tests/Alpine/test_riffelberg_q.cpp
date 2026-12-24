#include "RiffelbergRide.h"
#include <cassert>
#include <iostream>

using namespace EBMResortQ;
int main() {
    Cable c;
    Pose p{};
    assert(!c.Locate(0,p));
    const double dip=Cable::SchweigmattenFraction();
    assert(dip>0 && dip<1);
    // Invented support heights ONLY. Never treat as a site or safety survey.
    const std::vector<Support> profile{{0,190000,40},{dip,187000,80},{1,260000,0}};
    assert(Cable::Fit(profile,c));
    Pose first{}, last{};
    assert(c.Locate(0,first) && c.Locate(1,last));
    assert(first.East==Plan[0].East && first.South==Plan[0].South);
    assert(last.East==Plan[PlanSize-1].East && last.South==Plan[PlanSize-1].South);
    assert(std::abs(first.FloorZ-(190000-GripHeight)) < .001);
    assert(std::abs(last.FloorZ-(260000-GripHeight)) < .001);
    assert(!Cable::Fit({{0,190000,0},{dip,190001,0},{1,260000,0}},c));
    assert(c.Ready());
    int samples=0;
    for(int i=0;i<=4500;++i) {
        const double f=i/4500.;
        assert(c.Locate(f,p));
        assert(std::isfinite(p.East) && std::isfinite(p.South) && std::isfinite(p.FloorZ) && std::isfinite(p.YawRadians));
        assert(std::abs(p.Progress-f)<1e-9);
        ++samples;
    }
    const Clearances all{true,true,true}, noDoor{false,true,true}, noFuri{true,false,true}, noRiffelberg{true,true,false};
    Trip t;
    assert(!t.Install(profile,Stop::Furi,false));
    assert(t.Install(profile,Stop::Furi,true));
    assert(!t.Board(Stop::Riffelberg,0,all) && !t.Board(Stop::Furi,-1,all) && !t.Board(Stop::Furi,8,all));
    assert(!t.Board(Stop::Furi,0,noDoor));
    assert(t.Board(Stop::Furi,0,all));
    assert(!t.Board(Stop::Furi,1,all));
    assert(!t.Depart(noRiffelberg));
    assert(t.Depart(all));
    t.Advance(.5,all);
    assert(t.Current()==Phase::Closing);
    t.Advance(.1,noDoor);
    assert(t.Current()==Phase::Opening);
    t.Advance(2,all);
    assert(t.Current()==Phase::Boarding && t.Seat()==0);
    assert(t.Depart(all));
    t.Advance(DoorSeconds,all);
    assert(t.Current()==Phase::Moving);
    for(int i=0;i<449;++i) { t.Advance(1,all); assert(t.Current()==Phase::Moving); assert(t.Sample(p)); }
    t.Advance(1,noRiffelberg);
    assert(t.Current()==Phase::Moving && t.Seat()==0);
    assert(!t.CanRelease(all));
    t.Advance(.1,all);
    assert(t.Current()==Phase::Opening && t.Station()==Stop::Riffelberg);
    t.Advance(2,noDoor);
    assert(t.Current()==Phase::Opening);
    t.Advance(DoorSeconds,all);
    assert(t.Current()==Phase::Arrived);
    assert(!t.Released(noRiffelberg,true) && !t.Released(all,false));
    assert(t.Released(all,true) && t.Seat()==-1);
    assert(t.Board(Stop::Riffelberg,7,all) && t.Depart(all));
    t.Advance(DoorSeconds,all);
    for(int i=0;i<449;++i) { t.Advance(1,all); assert(t.Current()==Phase::Moving); }
    t.Advance(1,noFuri);
    assert(t.Current()==Phase::Moving);
    t.Advance(.1,all);
    assert(t.Station()==Stop::Furi && t.Current()==Phase::Opening);
    t.Advance(DoorSeconds,all);
    assert(t.Released(all,true));
    assert(t.Sample(p) && p.Progress==0.);
    std::cout << "Q portable: " << samples << " cable samples, both 450-second directions, blocked release/reopen passed. Synthetic support heights only.\n";
}
