#include "EBMStretchTargetRules.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace EBMStretchTarget;
static bool Near(double a,double b){return std::abs(a-b)<1e-6;}
int main(){
    const Point origin{};
    int growth=0,plans=0,charges=0;
    for(int l=1;l<=1000;++l){
        auto r=MaxReach(l);
        if(l>1){auto prev=MaxReach(l-1);assert(r.horizontal>prev.horizontal&&r.vertical>prev.vertical);++growth;}
        assert(Range(origin,{r.horizontal,0,0},l,1)==Result::Ready);
        assert(Range(origin,{0,0,r.vertical},l,1)==Result::Ready);
        assert(Range(origin,{r.horizontal+1,0,0},l,1)==Result::OutOfRange);
        assert(Range(origin,{0,0,r.vertical+1},l,1)==Result::OutOfRange);
        assert(Range(origin,{r.horizontal,r.vertical,0},l,1)==Result::OutOfRange);
        assert(Range(origin,{r.horizontal,0,r.vertical},l,1)==Result::OutOfRange);
        assert(Range(origin,{r.horizontal,0,0},l,.99)==Result::Charging);
        for(double charge:{0.0,.25,.5,.75,1.0}){
            const Point target{r.horizontal*.6*Power(charge),0,r.vertical*.6*Power(charge)};
            auto p=Choose(origin,target,l,charge,980,[](const Arc&){return true;});
            if(Distance(origin,target)<100){assert(p.result==Result::TooClose);continue;}
            assert(p.result==Result::Ready&&p.arc.Valid());
            const auto a=p.arc;
            assert(Near(a.At(0).x,0)&&Near(a.At(0).z,0));
            assert(Near(a.At(a.seconds).x,target.x)&&Near(a.At(a.seconds).z,target.z));
            // Verify the actual equation, not only At()'s exact endpoint shortcut.
            assert(Near(a.velocity.x*a.seconds,target.x));
            assert(Near(a.velocity.z*a.seconds-.5*a.gravity*a.seconds*a.seconds,target.z));
            assert(Near(a.At(a.velocity.z/a.gravity).z,a.apex));
            assert(a.segments>=a.seconds*60&&a.segments<=4096);
            ++plans;
        }
        const auto nearTop=Point{r.horizontal*.4,0,r.vertical*.75};
        int tries=0;
        auto retry=Choose(origin,nearTop,l,1,980,[&](const Arc&){return ++tries==3;});
        assert(retry.result==Result::Ready&&tries==3);
        assert(Choose(origin,nearTop,l,1,980,[](const Arc&){return false;}).result==Result::Blocked);
        assert(Choose(origin,{r.horizontal+1,0,0},l,1,980,[](const Arc&){assert(false);return true;}).result==Result::OutOfRange);
    }
    assert(Range(origin,{2000,0,600},1,1)==Result::OutOfRange);
    assert(Range(origin,{2000,0,600},100,1)==Result::Ready);
    assert(Range(origin,{0,0,-9000},1,1)==Result::OutOfRange);
    const double nan=std::numeric_limits<double>::quiet_NaN(), inf=std::numeric_limits<double>::infinity();
    assert(!Finite(nan)&&!Finite(inf)&&Unit(nan)==0);
    assert(Range(origin,{nan,0,0},1,1)==Result::NoTarget);
    assert(!MakeArc(origin,{100,0,0},inf,150).Valid());
    Pointer p;
    p.Press(0,0,true);assert(p.Tick(1,1,.10,true)==Phase::Pending);assert(p.Finish(true,false)==Release::Click);
    p.Press(0,0,true);assert(p.Tick(12,0,.05,true)==Phase::Orbit);assert(p.Tick(20,0,.25,true)==Phase::Orbit);assert(p.Finish(true,true)==Release::EndOrbit);
    p.Press(0,0,true);assert(p.Tick(0,0,.19,true)==Phase::Charging);assert(p.Tick(500,100,.25,true)==Phase::Charging);assert(p.Charge()>0);assert(p.Finish(true,true)==Release::Launch);
    p.Press(0,0,true);p.Tick(0,0,.2,true);assert(p.Finish(true,false)==Release::Cancel);
    p.Press(0,0,true);p.Tick(0,0,.2,true);p.Tick(0,0,.1,false);assert(p.Tick(0,0,.1,true)==Phase::Cancelled);assert(p.Finish(true,true)==Release::Cancel);
    p.Press(0,0,false);assert(p.Finish(true,true)==Release::Cancel);
    for(int i=0;i<1000;++i){
        p.Press(0,0,true);p.Tick(0,0,.18,true);
        double last=0;
        for(int step=0;step<120;++step){
            assert(p.Tick(i+step,step,.01,true)==Phase::Charging);
            assert(p.Charge()>=last&&p.Charge()<=1);last=p.Charge();++charges;
        }
        assert(Near(p.Charge(),1)); assert(p.Finish(true,i%2)==(i%2?Release::Launch:Release::Cancel));
    }
    std::cout<<"PASS: "<<growth<<" level increases, "<<plans<<" exact landing arcs, 1000 retry/block cases, "<<charges<<" held-pointer steps, tap/orbit/cancel/nonfinite tests\n";
}
