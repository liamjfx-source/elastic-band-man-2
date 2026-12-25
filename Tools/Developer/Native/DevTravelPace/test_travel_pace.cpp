#include "EBMDevTravelPaceRules.h"
#include <cassert>
#include <cmath>
using namespace EBMTravelPaceRules;
static bool near(double a,double b){return std::abs(a-b)<1e-8;}
int main(){
    int i=0;for(int expected:{1,2,5,10}){assert(Rate(i)==expected);i=Next(i);}assert(i==0);
    assert(near(PhasedElapsed(0,1,100,10),1)); // door
    assert(near(PhasedElapsed(1,1,100,10),5.6)); // split step into transit
    assert(near(PhasedElapsed(50,0,100,10),50)); // rate change alone cannot move
    assert(near(PhasedElapsed(50,.1,100,10),51));
    assert(near(PhasedElapsed(101.5,.11,100,10),101.7)); // split into arrival doors
    assert(near(PhasedElapsed(102,1,100,10),103)); // arrival door
    for(double x:{0.,1.6,50.,101.6,103.2}) assert(near(PhasedElapsed(x,.034,100,1),x+.034));
}
