#pragma once
#include "BTEDirector.h"
namespace bte {
// A target is a requested wrist base in the same room space as the relevant prop.
struct Blocking {
    const char* clip="Idle";
    double yaw=0,rate=1.,phase=-1.,height=1.,lean=0,turn=0,trail=0;
    V body{},base{},reach[2]{};
    double tuck=0.;
    double grip[2]{},nod=0.,tilt=0.,palm=0.,open=0.,somersault=0.,narrow=1.;
    bool loop=true;
    V world()const{return body;}
    void place(int side,V where,double weight=1.){reach[side]=where;grip[side]=clamp(weight);}
};
inline V carryPalm(const Play& s){return s.pos+aim(s.yaw)*.36+Y.spun(s.yaw)*.32+Z*1.153;}
inline V spoolTip(const World& w){
    auto& s=w.state();auto& h=s.hand;V hand=carryPalm(s);
    if(h.mode==Work::Selected){
        // Pinch a spare from the separate wrist reel, then lift it and show it.
        V reel=s.pos+V{.207,.19,.858}.spun(s.yaw);
        double lift=ramp(.58-s.pose.reach,.032,.419);
        hand=blend(reel,hand,lift)+Z*(.088*std::sin(pi*lift));
    }
    if(h.mode==Work::Draping){
        double reach=ramp(.58-s.pose.reach,0.,.103)*ramp(s.pose.reach,0.,.226);
        hand=blend(hand,s.pose.contact,reach);
    }
    if(h.mode==Work::Wound){
        Pair pair=w.anchors(h.rig);
        V peg=h.reverse?pair.a:pair.b;
        hand=blend(hand,peg,ease(h.wound*2.));
    }
    return hand;
}
inline double hello(double t){return ramp(t,0.,.58)*(1.-ramp(t,1.56,2.18));}
inline double handshake(double time,double base){return flutter(std::max(0.,time-base));}
Blocking directCoil(const World& w,const Director& d);
}
