#include "../../Source/ElasticBandManV2/StretchTargeting/EBMStretchTargetRules.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace EBMStretchTarget;
int main(){
    Pointer p;
    p.Press(0,0,true); assert(p.Tick(3,0,.06,true)==Phase::Pending);
    assert(p.Finish(true,true)==Release::Click);
    p.Press(0,0,true); assert(p.Tick(12,0,.04,true)==Phase::Orbit);
    assert(p.Tick(40,0,.3,true)==Phase::Orbit);
    assert(p.Finish(true,true)==Release::EndOrbit);
    p.Press(0,0,true); assert(p.Tick(1,1,.18,true)==Phase::Charging);
    assert(p.Tick(100,0,.2,true)==Phase::Charging); assert(p.Charge()>0);
    assert(p.Finish(true,false)==Release::Cancel);
    p.PressAim(true);
    for(int i=0;i<6;i++)p.Tick(100,80,.16,true);
    assert(p.Charge()>.99); assert(p.Finish(true,true)==Release::Launch);
    p.PressAim(true);p.Tick(0,0,.05,false);assert(p.Finish(true,true)==Release::Cancel);
    auto L=MaxReach(1000);assert(L.horizontal==19200&&L.vertical==6800);
    Point a{0,0,90},b{2500,0,500};assert(Range(a,b,1,1.)==Result::OutOfRange);
    assert(Range(a,b,100,1.)==Result::Ready);
    auto v=Choose(a,b,100,1.,980.,[](const Arc& arc){return arc.Valid();});
    assert(v.result==Result::Ready);assert(v.arc.Valid());
    auto q=v.arc.At(v.arc.seconds);assert(std::abs(q.x-b.x)<.001&&std::abs(q.z-b.z)<.001);
    auto blocked=Choose(a,b,100,1.,980.,[](const Arc&){return false;});
    assert(blocked.result==Result::Blocked);
    std::cout<<"portable input owner, range, locked endpoint math and blocked arc checks passed\n";
}
