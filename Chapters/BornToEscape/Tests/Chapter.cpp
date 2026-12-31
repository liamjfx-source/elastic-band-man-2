#include "Finish.h"
int main(){
    for(bool live:{false,true})for(bool alt:{false,true}){
        run::EndToEnd r;r.continuous=live;r.lab(alt,alt);r.collector();
        if(alt)r.street();else r.skyline();
        r.bridge();r.continuous=false;r.home();
        std::cout<<"BORN TO ESCAPE continuous="<<live<<" route="<<(alt?"canal":"roof")<<" checks="<<r.checks
                 <<" cues="<<r.events<<" seconds="<<r.time<<"\n";
    }
}
