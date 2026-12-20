#include "EBMElasticRules.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){
    using namespace EBMElastic;
    assert(RestLength(0)==0);
    assert(RestLength(160)==160);
    assert(Tension(100,160)==0);
    assert(Pull(150,160,-100,1)==0);
    assert(Pull(500,160,10000,1)==0);
    assert(Pull(500,160,-10000,1)==MaxAcceleration);
    assert(Pull(500,160,std::numeric_limits<double>::quiet_NaN(),1)==0);
    assert(BounceSpeed(std::numeric_limits<double>::infinity(),1)==0);
    int cases=0;
    for(int level=1;level<=1000;++level){
        double last=0;
        for(int d=160;d<=4160;d+=40){
            const double rest=RestLength(d);
            assert(rest>=160 && rest<=d);
            const double pull=Pull(d,rest,0,level);
            const double boost=ReleaseBoost(d,rest,level);
            assert(pull>=0&&pull<=MaxAcceleration);
            assert(boost>=0&&boost<=1350&&boost>=last-1e-9);
            assert(Pull(d,rest,500,level)<=pull);
            assert(Pull(d,rest,-500,level)>=pull);
            last=boost;++cases;
        }
        for(int charge=0;charge<=10;++charge){
            assert(BounceSpeed(charge/10.0,level)>=BounceSpeed(0,level));
            assert(BounceSpeed(charge/10.0,level)<=1860);
            ++cases;
        }
    }
    std::cout<<cases<<" elastic force/release/bounce combinations PASS\n";
}
