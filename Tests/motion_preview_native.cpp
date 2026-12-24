#include "EBMMotionPreviewRules.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace EBMMotionPreview;
int main(){
    Player p; Input in; in.grounded=true;
    assert(p.Step(in,.01f).clip==Clip::Idle);
    in.speed=200; assert(p.Step(in,.01f).clip==Clip::Native);
    in.speed=0; in.aiming=true; in.charge=1;
    auto full=p.Step(in,.01f); assert(full.clip==Clip::Stretch && full.seconds==18.f/30.f);
    p.StretchReleased(); in.aiming=false; in.grounded=false;
    assert(p.Step(in,.01f).clip==Clip::Stretch);
    for(int i=0;i<100;++i) p.Step(in,.01f);
    assert(p.Step(in,.01f).clip==Clip::Jump);
    in.grounded=true; assert(p.Step(in,.01f).clip==Clip::Land);
    for(int i=0;i<100;++i) p.Step(in,.01f);
    assert(p.Step(in,.01f).clip==Clip::Idle);
    p.Ping(); assert(p.Step(in,.01f).clip==Clip::BandPing);
    in.hanging=true; in.grounded=false; assert(p.Step(in,.01f).clip==Clip::Hang);
    in.hanging=false; in.mantling=true; assert(p.Step(in,.01f).clip==Clip::Mantle);
    in.mantling=false; in.grounded=true;
    for(int i=0;i<100;++i) p.Step(in,.01f);
    assert(p.Step(in,.01f).clip==Clip::Idle);
    in.grounded=false; in.mantling=true; assert(p.Step(in,.01f).clip==Clip::Mantle);
    in.mantling=false; assert(p.Step(in,.01f).clip==Clip::Jump);
    in.grounded=true;
    in.suspended=true; assert(p.Step(in,.01f).clip==Clip::Native);
    in.suspended=false; assert(p.Step(in,.01f).clip==Clip::Idle);
    // Cancelled charge does not produce a fake release; short charge can still recoil.
    in.aiming=true; in.charge=.2f; assert(p.Step(in,.01f).clip==Clip::Stretch);
    in.aiming=false; assert(p.Step(in,.01f).clip==Clip::Idle);
    for(int n=0;n<1000;++n){
        p.Reset(); in={}; in.grounded=true; in.aiming=true; in.charge=n/999.f;
        p.Step(in,.01f); p.StretchReleased(); in.aiming=false; in.grounded=false;
        float last=0; bool ended=false;
        for(int i=0;i<150;++i){auto f=p.Step(in,.01f); if(f.clip!=Clip::Stretch){ended=true;break;}assert(f.seconds>=last && f.seconds<=38.f/30.f);last=f.seconds;}
        assert(ended);
    }
    p.Reset(); in={}; in.grounded=true; in.aiming=true; in.charge=std::numeric_limits<float>::quiet_NaN();
    auto f=p.Step(in,std::numeric_limits<float>::infinity()); assert(f.clip==Clip::Stretch && f.seconds==0);
    std::cout<<"Motion preview PASS: 1000 charge/recoil traces and all seven animation transitions\n";
}
