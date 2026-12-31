#include "Core/BTEPerformance.h"
#include "Finish.h"
using namespace run;
int main(){
    EndToEnd r;
    Director d;
    double wave=0,secure=0,climb=0,arms=0;
    int frames=0;
    auto sample=[&](Player& player){
        auto& w=player.w;
        d.track(w,1./30.);
        auto& s=w.state();auto b=directCoil(w,d);
        r.check(b.body.finite()&&std::isfinite(b.height)&&std::isfinite(b.yaw)&&
             std::isfinite(b.tilt)&&b.narrow>.29&&b.height>.64,"finite rig input");
        for(int i=0;i<2;++i){
            r.check(b.reach[i].finite()&&b.grip[i]>=0&&b.grip[i]<=1,"wrist");
            if(b.grip[i]>.9)arms=std::max(arms,distance(s.pos+Z*1.23,b.reach[i]));
        }
        if(!s.p.free&&s.room()==Room::Chamber&&(!s.intro()||s.movie>23.95)){
            r.check(b.grip[0]==1.&&distance(b.reach[0],{.061,-.654,1.08})<1.e-5,"left cuff lock");
            ++secure;
        }
        if(b.palm>.95)++wave;
        if(s.pose.motion==Motion::Scramble&&b.grip[0]>.91)++climb;
        if(loaded(s.hand.mode)){
            auto centre=(b.reach[0]+b.reach[1])*.5;
            if(s.hand.rig==Rig::Giant){
                for(int side:{0,1})r.check(distance(giantGrip(w.pullPoint(),side),b.reach[side])<1.e-6,"both hands on bridle");
                if(s.hand.stepIn>=1.){
                    r.check(distance(w.pullPoint(),s.pos+V{-.197,0,1.16-s.hand.draw*.162})<1.e-6,
                            "launch pocket stays against shoulders");
                    r.check(b.grip[0]>.99&&b.grip[1]>.99,"two firm grips");
                }
            }else r.check(distance(centre,w.pullPoint())<1.e-4,"both hands pull same loop");
        }
        ++frames;
    };
    r.capture=sample;r.continuous=true;
    r.lab(false,false);r.collector();r.skyline();r.bridge();r.home();
    r.check(wave>=64&&secure>300&&climb>=4&&arms<8.2&&arms>3.,"gestures");
    std::cout<<"Rig directions "<<frames<<" sampled, "<<wave<<" wave frames, reach "<<arms<<" m\n";
}
