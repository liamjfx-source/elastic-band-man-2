// Test doubles implement only the world probes made by the native adapter.
// Positions here are deliberately synthetic and must never be used to site cars.
#include "SkylarkFlight.h"
#include "SkylarkControls.h"
#include "SkylarkSite.h"
#include "SkylarkCorridor.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace sky = fs05::skylark;
using namespace sky;
namespace {

long checks = 0;
void expect(bool ok, const char* label, int line) {
    ++checks;
    if (!ok) throw std::runtime_error(std::string(label)+" at line "+std::to_string(line));
}
#define MUST(expr) expect(bool(expr), #expr, __LINE__)

bool near(double a, double b, double tolerance=1.e-6) { return std::abs(a-b)<=tolerance; }
constexpr double H = 1./60.;
constexpr Pose start{{0,0,Ride},0};
constexpr Person visitor{{0,235,95},38,90};
constexpr Box district{{-6000,-7000,-40},{24000,7000,6000}};
constexpr Intent up{0,0,1}, down{0,0,-1}, ahead{1,0,0}, back{-1,0,0}, right{0,1,0};
constexpr Intent brake{0,0,0,true,false}, leave{0,0,0,false,true};

bool crosses(Point a, Point b, Box box) {
    double lo=0, hi=1;
    auto axis = [&](double from, double to, double low, double high) {
        if (std::abs(to-from)<1.e-10) return from >= low && from <= high;
        const double f=(low-from)/(to-from), g=(high-from)/(to-from);
        lo = std::max(lo, std::min(f,g)); hi = std::min(hi, std::max(f,g));
        return lo<=hi;
    };
    return axis(a.x,b.x,box.min.x,box.max.x) && axis(a.y,b.y,box.min.y,box.max.y) &&
           axis(a.z,b.z,box.min.z,box.max.z);
}

struct Block {
    Box bounds;
    Pad id = NoPad;
    bool path = false;
};

class City final : public Space {
public:
    bool vision = true, leftOpen = true, rightOpen = true, pavement = true, ground = true;
    bool mark = true, gap = false, mix = false, slope = false, unloaded = false;
    double padSize = 750, edge = 22500, streetZ = 0;
    std::vector<Block> blocks;
    mutable int scans = 0;
    mutable double widest = 0;

    bool clear(Pose from, Point to, double width, double turn) const override {
        ++scans;
        widest = std::max(widest, width);
        if (unloaded) return false;
        const auto n = from.nose();
        const double dx=std::abs(n.x)*(HalfLength+turn)+std::abs(n.y)*(width+turn);
        const double dy=std::abs(n.x)*(width+turn)+std::abs(n.y)*(HalfLength+turn);
        for (auto& block : blocks) {
            auto box = block.bounds;
            box.min=box.min-Point{dx,dy,High};
            box.max=box.max+Point{dx,dy,Low};
            if (crosses(from.centre,to,box)) return false;
        }
        return true;
    }
    bool floor(Point p, double depth, Surface& out) const override {
        ++scans;
        if (unloaded) return false;
        bool have = false;
        auto consider = [&](double z, Pad id, bool road, bool walk) {
            if (z>p.z || z<p.z-depth || (have && z<=out.floorZ)) return;
            out = {z,id,road,walk};
            have = true;
        };
        if (ground) {
            const bool onPad = std::max(std::abs(p.x),std::abs(p.y)) <= padSize && mark;
            const bool missing = gap && p.x>210 && p.y>100;
            const double grade = slope && p.x>210 && p.y>100 ? 20. : 0.;
            const Pad tag = !onPad || missing ? NoPad : (mix && p.x>210 && p.y>100 ? 3u : 1u);
            consider(streetZ+grade,tag,p.x<edge,pavement && p.x<edge);
        }
        for (const auto& block : blocks) {
            const auto& b = block.bounds;
            if (p.x>=b.min.x && p.x<=b.max.x && p.y>=b.min.y && p.y<=b.max.y)
                consider(b.max.z,block.id,block.path,block.id!=NoPad);
        }
        return have;
    }
    bool door(Point, Point to, double, double) const override {
        return !unloaded && (to.y>0 ? rightOpen : leftOpen);
    }
    bool line(Point, Point) const override { return vision && !unloaded; }
};

struct Trip {
    City city;
    Flight flight;
    int lifting=0, landing=0;
    void parked() {
        MUST(flight.park(start,district,1,city));
        MUST(!flight.park(start,district,1,city));
        MUST(flight.ready() && !flight.motion().occupied());
    }
    void startTrip() {
        parked();
        MUST(flight.board(visitor,city));
        MUST(!flight.board(visitor,city));
        for (int n=0; n<5; ++n) {
            MUST(flight.drive(H,leave,city).event==Event::None);
            MUST(flight.wantsRelease());
        }
        tick({});
        MUST(!flight.wantsRelease());
    }
    const Motion& car() const { return flight.motion(); }
    Decision tick(Intent input, double dt=H) {
        auto d=flight.drive(dt,input,city);
        if (d.event==Event::Lifted) ++lifting;
        if (d.event==Event::TouchedDown) ++landing;
        const auto& m=car();
        MUST(m.pose.valid() && std::isfinite(m.speed) && std::isfinite(m.climb));
        MUST(m.charge>=0 && m.charge<=100 && m.fans>=0 && m.fans<=90);
        MUST(district.holds(m.pose,m.airborne()?FanWidth:GroundWidth));
        return d;
    }
    void run(double seconds, Intent in={}, double dt=H) {
        int frames=int(std::ceil(seconds/dt));
        for (int i=0; i<frames; ++i) tick(in,dt);
    }
    void hover(double dt=H) {
        MUST(tick(up,dt).event==Event::Lifted);
        run(.85,{},dt);
        MUST(car().airborne() && near(car().pose.centre.z,Ride+350) && near(car().climb,0));
        MUST(near(car().fans,90) && lifting==1);
    }
    void stopAndExit() {
        run(.5,brake);
        tick({});
        auto d = tick(leave);
        MUST(d.event==Event::ExitReady);
        MUST(car().occupied());
        MUST(flight.finishExit(true));
        MUST(!car().occupied() && !flight.finishExit(true));
        MUST(!car().airborne() && near(car().speed,0));
    }
};

#include "ControlChecks.inl"
#include "SiteChecks.inl"
#include "CorridorChecks.inl"

void boardingAndParking() {
    City city;
    Flight test;
    MUST(!test.board(visitor,city));
    MUST(!test.park(start,district,0,city));
    MUST(!test.park(start,district,2,city));
    MUST(!test.park({{0,0,99},0},district,1,city));
    MUST(!test.park(start,{},1,city));
    city.gap=true;
    MUST(!test.park(start,district,1,city));
    city.gap=false; city.slope=true;
    MUST(!test.park(start,district,1,city));
    city.slope=false; city.mix=true;
    MUST(!test.park(start,district,1,city));
    city.mix=false;
    city.blocks.push_back({{{-200,135,185},{200,145,410}}});
    MUST(!test.park(start,district,1,city));
    city.blocks.clear();
    MUST(test.park(start,district,1,city));
    MUST(!test.canBoard({{999,0,0},38,90},city));
    MUST(!test.canBoard({{0,208,95},0,90},city));
    city.vision=false;
    MUST(!test.board(visitor,city));
    city.vision=true; city.ground=false;
    MUST(!test.board(visitor,city));
    city.ground=true;
    MUST(test.board(visitor,city));
    for(int i=0;i<60;++i) test.drive(H,{1,1,1,false,true},city);
    MUST(test.wantsRelease() && !test.motion().airborne() && near(test.motion().pose.centre.x,0));
    MUST(!test.finishExit(true));
}

void doorsAndFocus() {
    Trip t;
    t.startTrip();
    t.city.pavement=false;
    MUST(t.tick(leave).event==Event::None && t.flight.tip()==Advice::Door);
    t.tick({}); t.city.pavement=true;
    t.city.leftOpen=t.city.rightOpen=false;
    MUST(t.tick(leave).event==Event::None);
    t.city.leftOpen=true;
    MUST(t.tick(leave).event==Event::None); // still held
    t.tick({});
    auto out=t.tick(leave);
    MUST(out.event==Event::ExitReady && out.dismount.y<0 && near(out.dismount.z,95));
    t.run(.3,ahead);
    MUST(near(t.car().pose.centre.x,0) && !t.flight.finishExit(false));
    MUST(t.car().occupied() && t.tick(leave).event==Event::None);
    t.tick({});
    t.hover();
    MUST(t.tick(leave).event==Event::None && t.flight.tip()==Advice::AirExit);
    t.run(.3,ahead);
    t.flight.suspend();
    const auto spot=t.car().pose.centre;
    t.run(.3,down);
    MUST(t.car().airborne() && t.flight.wantsRelease() && near((t.car().pose.centre-spot).length(),0));
    t.tick({});
    t.run(1.8,down);
    MUST(!t.car().airborne() && t.landing==1);
    t.stopAndExit();
    MUST(t.flight.board(visitor,t.city));
}

void rejectsAndRecovery() {
    Trip t;
    t.startTrip();
    t.city.blocks.push_back({{{-100,-310,200},{100,310,208}}});
    t.run(.4,up);
    MUST(!t.car().airborne() && t.flight.tip()==Advice::Above);
    t.city.blocks.clear();
    t.hover();
    t.city.mark=false;
    t.run(1.3,down);
    MUST(t.car().airborne() && t.landing==0 && t.car().pose.centre.z>=Ride);
    MUST(t.tick(leave).event==Event::None);
    t.city.mark=true; t.city.gap=true;
    t.run(1.,down);
    MUST(t.car().airborne());
    t.city.gap=false; t.city.mix=true;
    t.run(.6,down);
    MUST(t.car().airborne());
    t.city.mix=false; t.city.unloaded=true;
    t.run(.6,down);
    MUST(t.car().airborne() && t.flight.tip()==Advice::Clearance);
    t.city.unloaded=false;
    t.run(1.,down);
    MUST(t.car().mode==Mode::Driving && t.landing==1 && near(t.car().pose.centre.z,Ride));
    t.stopAndExit();
}

void climbingAndObstacles() {
    Trip t;
    t.startTrip();
    t.run(5.,up);
    MUST(t.car().airborne() && near(t.car().pose.centre.z,district.max.z-High));
    t.city.blocks.push_back({{{2200,-500,0},{2201,500,6500}}});
    t.run(3.,ahead,.125);
    MUST(t.car().pose.centre.x+HalfLength < 2200 && t.car().pose.centre.x>1900);
    MUST(t.car().speed<100 && t.city.widest>=FanWidth);
    const double before=t.car().pose.centre.x;
    t.tick(back,4.);
    MUST(t.car().pose.centre.x < before && t.car().pose.centre.x > before-110);
    t.city.blocks.clear();
    t.run(8.,ahead);
    MUST(t.car().pose.centre.x+HalfLength<=district.max.x && t.car().pose.centre.x>23500);
    MUST(t.tick(leave).event==Event::None);
    Trip u;
    u.startTrip(); u.hover();
    u.run(1.,right);
    MUST(near(u.car().pose.yaw,68) && near(u.car().yoke,1));
    u.run(1.,ahead);
    MUST(u.car().pose.centre.y>410 && u.car().pose.centre.x>170);
    u.run(.8,brake);
    MUST(near(u.car().speed,0) && near(u.car().yoke,0));
}

void twoHeights(double dt) {
    Trip t;
    t.city.blocks.push_back({{{4650,-1800,0},{11000,1800,2150}},2,true});
    t.startTrip();
    t.run(2.,up,dt);
    t.run(.9,{},dt);
    MUST(t.car().pose.centre.z>2400);
    t.run(3.3,ahead,dt);
    MUST(t.car().pose.centre.x>5000 && t.car().speed>3350);
    t.run(3.,down,dt);
    MUST(t.car().mode==Mode::Driving && t.landing==1);
    MUST(near(t.car().pose.centre.z,2150+Ride) && t.car().underneath==2);
    t.stopAndExit();
    const auto at = t.car().pose.centre;
    const Person again{at+Point{0,235,12},38,90};
    MUST(t.flight.board(again,t.city));
    t.tick({});
    t.run(1.,up,dt);
    t.run(.6,{},dt);
    const int turns=int(std::ceil(180./(68.*dt)));
    for(int i=0;i<turns;++i) t.tick({0,180./(68.*dt*turns),0},dt);
    MUST(near(std::abs(t.car().pose.yaw),180));
    t.run(3.3,ahead,dt);
    t.run(2.,brake,dt);
    MUST(near(t.car().pose.centre.x,0,100));
    t.run(4.,down,dt);
    MUST(t.car().mode==Mode::Driving && t.landing==2 && t.lifting==2);
    MUST(near(t.car().pose.centre.z,Ride) && t.car().underneath==1);
    t.stopAndExit();
    std::cout<<"Street -> roof -> street, "<<std::lround(1./dt)<<" Hz, "
             <<t.city.scans<<" synthetic world queries\n";
}

void groundAndResource() {
    Trip t;
    t.startTrip();
    t.city.edge=850;
    t.run(2.,ahead);
    MUST(t.car().pose.centre.x>660 && t.car().pose.centre.x<700);
    t.run(.35,back);
    MUST(t.car().speed < -100);
    MUST(t.tick(leave).event==Event::None && t.flight.tip()==Advice::SlowDown);
    t.run(.5,brake);
    t.hover();
    t.run(650.,{},.125);
    MUST(near(t.car().charge,0) && t.car().airborne() && !t.car().aligned);
    MUST(t.flight.tip()==Advice::Align);
    t.run(1.3,up);
    MUST(near(t.car().climb,700));
    t.run(5.,down);
    // The centre is over the pad but one contact is 73 cm outside it.
    MUST(t.car().airborne() && t.flight.tip()==Advice::Align);
    MUST(t.car().pose.centre.x<t.city.padSize && t.car().pose.centre.x+224>t.city.padSize);
    MUST(near(t.car().charge,0));
    t.run(.5,back);
    t.run(.5,brake);
    MUST(t.car().pose.centre.x+224<t.city.padSize);
    t.run(2.,down);
    MUST(!t.car().airborne() && t.car().charge>0);
    t.run(8.);
    MUST(near(t.car().charge,100));
}

void invalidAndHitch() {
    Trip t;
    t.startTrip();
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    const auto inf=std::numeric_limits<double>::infinity();
    for (auto x : {nan,inf,-inf}) {
        for (Intent input : {Intent{x},Intent{0,x},Intent{0,0,x}}) {
            t.tick(input);
            MUST(t.flight.wantsRelease() && t.flight.tip()==Advice::Input);
            t.tick({});
        }
        t.tick(ahead,x);
        MUST(t.flight.wantsRelease() && near(t.car().speed,0));
        t.tick({});
    }
    t.tick(ahead,-H);
    MUST(t.flight.wantsRelease());
    t.tick({});
    t.tick({14,-17,0},4.);
    MUST(t.car().speed<=130.000001 && t.car().pose.centre.length()<86);
}
}

int main() {
    try {
        boardingAndParking();
        doorsAndFocus();
        rejectsAndRecovery();
        climbingAndObstacles();
        deviceChecks();
        siteChecks();
        corridorChecks();
        for (double fps : {15.,24.,30.,60.,90.,120.,144.,240.}) twoHeights(1./fps);
        groundAndResource();
        invalidAndHitch();
        std::cout<<"Flight checks passed: "<<checks<<" assertions (synthetic geometry)\n";
    } catch(const std::exception& problem) {
        std::cerr<<"FAIL "<<problem.what()<<'\n';
        return EXIT_FAILURE;
    }
}
