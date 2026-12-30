#pragma once
#include "BTEWorld.h"
namespace bte {
inline constexpr V loadBay{1.42,-3.67,1.1};
inline constexpr V pressCatch{10.73,2.11,1.07};
inline constexpr V fanBridge{8.09,.04,4.19};
inline constexpr V laserSwitch{3.06,1.57,1.12};
inline constexpr V powerBars[]={{4.99,0,4.06},{9.33,0,4.06}};
inline constexpr V furnaceEscape{9.62,-3.477,1.09};
inline constexpr V rescueSpool{5.967,-1.193,3.443};
inline constexpr double sleepTime=5.03;
inline constexpr V liftBars[]={{5.89,0,5.3},{10.25,.3,5.12}};
inline constexpr V lockerPrint{1.208,3.34,1.119};
inline constexpr V deskPrint{7.175,.759,1.128};
inline constexpr V archiveFile{7.28,-.31,1.018};
// Dimensions and timings are shared by collision, the floor optics and HUD.
// Thresholds resolve on the next fixed simulation tick, never in a UI timer.
inline constexpr double netFollow=.51,netWarning=1.80,clawFollow=1.58,clawClose=2.49,
    clawFinish=.72,socketRadius=1.22,snagSeconds=18.,netRadius=.76;
inline Rig wristRig(int arm){return arm==0?Rig::ClawL:Rig::ClawR;}
struct Threat {
    enum Shape { Clear, Stripes, Corners, Jaws, Snared, SocketFree };
    Shape shape=Clear;
    V ground{};
    bool net=false,linked=false,holding=false;
    double remaining=0.;
};
inline bool overSocket(V target,int arm){
    return horizontal(target,playerSocket(arm))<socketRadius;
}
inline Threat threat(const Play& s){
    Threat q;
    auto& b=s.p.boss;
    if(s.room()!=Room::Collector||b.phase==Boss::Down||s.recover)return q;
    q.ground=b.target.flat();
    switch(b.phase){
    case Boss::NetAim:case Boss::NetOut:
        q.net=true;q.shape=b.phase==Boss::NetAim&&b.clock<netFollow?Threat::Stripes:Threat::Corners;
        break;
    case Boss::Reach:case Boss::Grab:
        q.linked=overSocket(q.ground,b.stage);
        q.shape=b.phase==Boss::Grab?Threat::Jaws:b.clock<clawFollow?Threat::Stripes:Threat::Corners;
        // Lock on the socket at the exact same position that the grab will use.
        if(q.linked&&q.shape!=Threat::Stripes)q.ground=playerSocket(b.stage);
        break;
    case Boss::Snag:case Boss::Exposed:{
        auto rig=wristRig(b.stage);
        q.holding=s.hand.rig==rig||tied(s.p,rig);
        q.shape=b.phase==Boss::Snag?Threat::Snared:Threat::SocketFree;
        q.ground=playerSocket(b.stage);
        q.remaining=clamp(1.-b.clock/snagSeconds);
        break;}
    default:break;
    }
    return q;
}
inline constexpr V giantCable[]={{4.61,-2.23,.941},{6.64,2.23,.946}};
inline constexpr V canopy{18.07,0,-3.64};
inline constexpr V craneHook{8.73,0,4.04};
inline constexpr V gutter{21.947,.14,-1.016};
inline constexpr V railGrab[]={{5.78,.13,4.29},{11.07,-.163,4.41}};
inline constexpr V guide{17.77,.61,0};
inline constexpr V jetty{24.34,1.403,.47};
inline constexpr V deed{12.766,-.58,1.17},benchHome{15.48,3.78,.98},sleepHere{17.4,-2.05,0};
inline constexpr V grove[]={{21.279,-8.13,0},{32.58,11.377,0},{35.125,-10.274,0},
                           {13.83,-10.91,0},{24.14,13.13,0}};
inline constexpr V woodPile[]={{8.4,1.95,0},{10.64,3.11,0},{11.16,-3.4,0},{13.84,6.14,0},
                              {15.6,-6.86,0},{18.13,6.06,0},{23.38,-5.28,0},{28.1,1.34,0}};
inline constexpr V supplyTable{1.14,3.122,0};
inline V crates(int i,double water){
    return {3.26+1.68*i,1.921+.3*(i%2),.284+water*(1.37+i*.18)};
}
inline double platformY(const Play& s){return s.safe(Rig::Platform)?0.:2.5*std::sin(s.clock.elapsed*1.24);}
inline double laserGap(const Play& s){
    return s.safe(Rig::Laser)?-1.72:std::sin(2.2*s.clock.elapsed)*2.5;
}
inline double pressTravel(const Play& s,Rig r){
    auto& m=s.mech(r);
    return m.held&&!s.safe(r)&&!m.attempt?1.:m.travel;
}
inline constexpr double returnSea=-2.39;
inline bool footprint(V p,double x,double y,double w,double h){return std::abs(p.x-x)<w*.5&&std::abs(p.y-y)<h*.5;}
inline bool roof(V p){
    return footprint(p,2.18,0,8.03,7.03)||footprint(p,13.3,0,4.32,6.32)||
           footprint(p,24.96,0,5.86,6.417)||footprint(p,34.42,0,6.91,5.8);
}
inline double roofZ(V p){return p.x<7?0.:p.x<17?-1.09:p.x<30?-1.14:-2.43;}
// The recessed shop leaves a kerb even at the inside corner of the canal.
inline constexpr V tallyWheel{19.741,-5.45,-8.806};
inline constexpr V belowShop{18.463,-6.224,-10.};
inline constexpr double slatFront=-5.079;
inline constexpr double winding=3.175;
inline double openingHeight(const SceneTime& t){return (1.-ease(t.shutter))*winding;}
inline bool streetShelter(V p){
    return p.z<-8.5&&footprint(p,18.5,-6.763,4.81,3.164);
}
inline V dronePlace(int i,double t){
    return {12.81+19.91*i+3.*std::sin(.76*t+i),-3.5+5.8*std::sin(t*.68+i),4.83+std::sin(1.59*t)};
}
inline V droneLook(int i,double t){
    return {12.85+19.91*i+4.12*std::sin(.65*t+i),5.34*std::sin(.91*t+.6*i),-1.34};
}
// One fixed clock drives Arthur, hull, passenger, wash, shot cuts and audio.
inline constexpr double boarding=3.82,passage=21.4,stepAshore=2.2,voyage=boarding+passage+stepAshore;
inline constexpr V cushion{-.012,.013,.172};
inline double underway(double q){return clamp((q*voyage-boarding)/passage);}
inline double tide(double q){
    // Integral of a trapezoidal speed curve with ease-in/out. Zero speed at both piers.
    constexpr double acceleration=.217;
    double t=underway(q),z=std::min(t,1.-t);
    double d=z<acceleration?z*z/(2.*acceleration):z-.5*acceleration;
    d/=1.-acceleration;
    return t<.5?d:1.-d;
}
inline V channel(double d){
    V end=coastOffset+islandMoor;
    const double bend=std::sin(pi*d);
    return X*(d*end.x)+Y*(end.y*ease(d)+4.48*bend*bend);
}
inline double boatYaw(double q){
    double d=tide(q);
    return bearing(channel(clamp(d+.0001))-channel(clamp(d-.0001)));
}
inline V boatAt(double q){
    const auto t=underway(q);
    double lift=.057*std::sin(19.*pi*t)*ramp(t,0.,.073)*(1.-ramp(t,.93,1.));
    return channel(tide(q))+Z*lift;
}
inline V apron(double time,V start){
    // Walk through the open crowd, down the timber stair and hop over the gunwale.
    constexpr V lip{-.639,-4.326,3.61},pier{-.639,-1.896,1.19};
    if(time<1.58)return blend(start,lip,ramp(time,0.,1.58));
    if(time<2.9){
        double f=ramp(time,1.58,2.9);
        return blend(lip,pier,f)+Z*(.042*std::abs(std::sin(f*pi*11.)));
    }
    double t=clamp((time-2.9)/(boarding-2.9));
    return blend(pier,cushion,t)+Z*(4.*t*(1.-t)*.928);
}
inline V disembark(double time){
    double f=ramp(time,.51,stepAshore);
    V start=islandMoor+cushion,finish=spawn(Room::Island);
    return blend(start,finish,f)+Z*(4.14*f*(1.-f));
}
inline V passenger(double q,V start){
    double t=q*voyage;
    if(t<boarding)return apron(t,start);
    if(t>boarding+passage)return coastOffset+disembark(t-boarding-passage);
    return boatAt(q)+cushion.spun(boatYaw(q));
}
inline double firstLight(double q){return ramp(underway(q),.024,.79);}
inline double handOver(double q){return ramp(q*voyage,boarding+passage-.23,voyage);}
// The lean-to fits the original no-build area. Both uprights stay clear
// of any legal chest position, including chests made by the v2 draft.
inline constexpr V canopyPlan{15.49,3.8,1.044};
inline V canopyPost(int k){return {16.153,3.78+1.197*k,0.};}
inline bool plot(V p,bool expanded){
    return p.x>12.02&&p.x<(expanded?30.66:23.1)&&p.y>(expanded?-7.14:-5.12)&&p.y<(expanded?9.:5.71);
}
inline bool ashore(V p){
    if(p.x<6.52)return std::abs(p.y)<1.45;
    return p.x>7.2+.68*std::sin(p.y*.72)+.018*p.y*p.y||std::abs(p.y)<1.44;
}
inline bool spotForChest(V pos,bool expanded){
    if(!plot(pos,expanded))return false;
    if(footprint(pos,17.6,-2.63,5.86,4.07)||footprint(pos,15.48,3.78,3.464,3.33)
        ||horizontal(pos,{19.18,2.98,0})<1.973||horizontal(pos,deed)<1.31)return false;
    for(auto w:woodPile)if(horizontal(w,pos)<.961)return false;
    return true;
}
}
