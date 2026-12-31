#include "Pilot.h"
#include "Core/BTEWitness.h"
using namespace run;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::string mode=argv[1];
    if(mode!="roof"&&mode!="canal")return 2;
    const bool road=mode=="canal";
    Pilot p;p.device=Device::Xbox;p.hz=30;p.practice=!road;p.listen=true;
    qa::Witness live;
    auto before=archive::encode(p.w.snapshot(),1);
    auto report=[](const char* label,int value){
        std::cout<<"SIM "<<label<<" "<<value<<'\n';
    };
    report("begin",0);
    live.observe(p.s(),false,report);
    if(archive::encode(p.w.snapshot(),1)!=before)return 3;
    p.observer=[&](Pilot& current){live.observe(current.s(),current.d.filmSkipped,report);};
    p.complete(road,road);
    p.improve();
    const auto bytes=archive::encode(p.w.snapshot(),3);
    if(bytes.empty())return 4;
    Snapshot last{};uint64_t sequence=0;
    World restored;
    if(!archive::decode(bytes,last,sequence)||sequence!=3||!restored.resume(last))return 5;
    qa::Witness fresh;report("begin",1);fresh.observe(restored.state(),false,report);
    if(archive::encode(restored.snapshot(),sequence)!=bytes)return 6;
}
