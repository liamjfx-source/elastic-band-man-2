#include "Finish.h"
int main(){
    for(bool canal:{false,true}){
        run::EndToEnd r;r.cycleAudit=true;r.continuous=true;
        r.lab(canal,canal);r.collector();
        if(canal)r.street();else r.skyline();
        r.bridge();r.home();
        std::cout<<"Focus path "<<(canal?"canal":"roof")<<" actions="<<r.directed
                 <<" presses="<<r.switches<<" maximum="<<r.maxSwitches<<"\n";
    }
}
