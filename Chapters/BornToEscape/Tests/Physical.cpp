#include "Pilot.h"
using namespace run;
int main(){
    for(bool road:{false,true})for(auto kind:{Device::Xbox,Device::Keys,Device::Touch}){
        Pilot pilot;
        pilot.device=kind;pilot.hz=kind==Device::Keys?60.:30.;
        pilot.practice=!road;pilot.tapToHold=(kind==Device::Touch&&!road)||(kind==Device::Xbox&&road);
        pilot.reduced=pilot.tapToHold;pilot.complete(road,road);
        std::cout<<"continuous device "<<index(kind)<<" interactions="<<pilot.interactions
                 <<" touch="<<pilot.hitTests<<" cycles="<<pilot.cycled<<" time="<<pilot.time<<"\n"<<std::flush;
    }
}
