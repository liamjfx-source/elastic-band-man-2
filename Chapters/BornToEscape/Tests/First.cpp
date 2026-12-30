#include "Player.h"
using namespace run;
int main(){
    World normal,skipped;
    normal.advance(45.);skipped.act({Action::Skip});
    if(archive::encode(normal.snapshot(),1)!=archive::encode(skipped.snapshot(),1))return 2;
    for(bool skip:{false,true}){
        Player p;p.opening(skip);p.bench();p.testJournal();
        std::cout<<"opening skip="<<skip<<" checks="<<p.checks<<" cues="<<p.events
                 <<" game_seconds="<<p.time<<" record_bytes="<<archive::encode(p.w.snapshot(),1).size()<<"\n";
    }
}
