#pragma once
#include "BTEVector.h"

namespace bte {
// Absolute seconds on the 48 kHz reporter clock. One camera source for Sequencer,
// the runtime director, reduced motion, and portable continuity checks.
enum class Set { Lab, Skyline, Bridge };
enum class Cut { Storm, Swing, Reporter, Assembly, Hands, Order, March, Signal, Banner, Monitor, Shoulder, Free };
struct Lens {V eye,look; double fov;};
struct Shot {Cut cut;Set set;double start,end;Lens a,b;};
inline constexpr double duration=45.;
inline constexpr V monitor{2.29,-.05,1.59};
inline constexpr V chamberSpawn{-.34,0,0};
inline constexpr Lens initialView{{-1.39,.27,1.56},{2.18,0,1.29},78.};
inline constexpr std::array<Shot,11> shots{{
    {Cut::Storm,Set::Skyline,0,2.58, {{-65,-69,54},{79,6,21},70}, {{-42,-51,36},{62,4,13},62}},
    {Cut::Swing,Set::Skyline,2.58,4.14, {{-5,-15,3.9},{2,-6,2},58}, {{-1,-12,2.35},{3,-6,1.9},52}},
    {Cut::Reporter,Set::Bridge,4.14,6.94, {{9.9,.32,1.62},{13.05,0,1.6},44}, {{10.93,.1,1.65},{13.05,0,1.6},38}},
    {Cut::Assembly,Set::Lab,6.94,14., {{-1.36,-3.95,2.3},{.17,.19,1.1},62}, {{2.32,-2.27,1.94},{-.19,.04,1.18},54}},
    {Cut::Hands,Set::Lab,14.,20.85, {{2.02,-.98,1.46},{.05,0,1.27},49}, {{1.80,-.78,1.53},{.01,.14,1.35},43}},
    {Cut::Order,Set::Lab,20.85,26.85, {{2.47,2.43,1.48},{1.07,.12,1.28},51}, {{1.21,2.35,1.55},{.08,.11,1.19},60}},
    {Cut::March,Set::Bridge,26.85,30.15, {{4.2,-4.7,2.58},{18.6,0,1.12},61}, {{8.95,-3.6,1.9},{17.9,.1,1.38},56}},
    {Cut::Signal,Set::Bridge,30.15,35., {{-2.7,3.55,5.8},{19.6,0,1.4},59}, {{-.9,1.15,3.42},{18.8,0,1.4},53}},
    {Cut::Banner,Set::Bridge,35.,38.7, {{10.8,-.37,2.6},{17.8,0,2.13},54}, {{12.4,.28,2.36},{17.8,0,2.1},56}},
    {Cut::Monitor,Set::Lab,38.7,41.9, {{1.92,-.05,1.59},monitor,61}, {{.43,.4,1.52},monitor,53}},
    {Cut::Shoulder,Set::Lab,41.9,45., {{.43,.4,1.52},monitor,53}, initialView}
}};
struct Sweep {int pulse;double x,intensity;};
inline Sweep torches(double t,bool steady=false){
    if(steady)return {3,.5,.78};
    double period=std::fmod(std::max(0.,t),6.);
    if(period>=4.8)return {0,1.,.26};
    int i=int(period/1.6);double q=(period-1.6*i)/1.6;
    return {i+1,ease(q),.26+.74*std::pow(std::sin(pi*q),2.)};
}
struct Frame {
    Lens lens=initialView;
    Set set=Set::Lab;
    Cut cut=Cut::Free;
    double tech=0,coil=0,voss=0,lock=0,wake=1,retreat=1,linen=1;
    Sweep lights{};
    bool live=false,leak=false;
};
inline Frame frame(double t,bool reduced=false){
    Frame f;
    if(t>=duration)return f;
    t=std::max(0.,t);
    for(const auto& s:shots)if(t<s.end){
        f.cut=s.cut;f.set=s.set;double u=ease((t-s.start)/(s.end-s.start));
        if(reduced&&s.start<38.7)u=.5;
        f.lens={blend(s.a.eye,s.b.eye,u),blend(s.a.look,s.b.look,u),blend(s.a.fov,s.b.fov,u)};
        if(s.cut==Cut::Shoulder){ // arc around the hand and head instead of flying through them
            f.lens.eye+=V{0,.54,.36}*std::sin(pi*u);
        }
        break;
    }
    f.live=f.set==Set::Bridge;
    f.leak=t>=6.94&&t<26.85;
    f.wake=ramp(t,10.45,13.52);
    f.tech=ramp(t,15.28,16.33)*(1.-ramp(t,19.93,21.18));
    f.coil=ramp(t,18.29,19.41)*(1.-ramp(t,21.16,22.86))+ramp(t,40.17,41.94)*(1.-ramp(t,43.62,45.));
    f.voss=ramp(t,7.86,10.57)*(1.-ramp(t,11.31,12.32))+ramp(t,21.14,23.17)*(1.-ramp(t,24.,25.53));
    f.lock=ramp(t,23.04,23.85);f.retreat=ramp(t,22.3,25.48);
    f.linen=ramp(t,27.01,33.65);f.lights=torches(t-30.15,reduced);
    return f;
}
// Same gesture with an unhurried wind-up used on both sides of the glass,
// in Arthur's response and the optional return wave.
inline double flutter(double t){return .11*std::sin(2.*pi*t*1.08);}
inline constexpr const char* welcome =
    "I saw you wave. I thought, somebody ought to wave back. I've got a bit of land on my island. "
    "There's a tent up there already. It's yours if you fancy it.";
inline constexpr const char* banner="ELASTIC BAND MAN\nFOLLOW THE LIGHTS\nWE'LL GET YOU OUT";
inline constexpr const char* firstGoal="ESCAPE THE LABORATORY\nREACH THE PEOPLE ON THE BRIDGE";
}
