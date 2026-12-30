#include "Stage/BTEMount.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace bte;
using namespace bte::art;
using Clock=std::chrono::steady_clock;

int main(){
    std::cout<<"tier\tstage\tvertices\ttriangles\tsections\tlogical components\tstatic MiB\ttransfer model MiB (not engine)\tconstruction ms\n";
    int invalid=0;
    Production stage;
    for(int q:{1,2})for(int i=-1;i<int(rooms);++i){
        auto begin=Clock::now();
        if(i<0)stage.prologue(q);
        else stage.build(Room(i),q);
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        auto b=budget(stage.scene);
        uint64_t bytes=0,largest=0;
        for(auto& part:stage.scene){
            for(auto& [finish,mesh]:part.sections){
                bytes+=mesh.vertices.capacity()*sizeof(Vertex)+mesh.indices.capacity()*sizeof(uint32_t);
                // Allow 192 bytes per procedural vertex, plus one copy of the
                // largest single section during transfer. Excludes engine and RHI.
                largest=std::max<uint64_t>(largest,mesh.vertices.size()*192+mesh.indices.size()*4);
            }
        }
        double live=bytes/1048576.;
        double staging=live+double(largest+b.vertices*192+b.triangles*12)/1048576.;
        std::cout<<q<<"\t"<<(i<0?"Prologue":names[i])<<"\t"<<b.vertices<<"\t"<<b.triangles
                 <<"\t"<<b.batches<<"\t"<<stage.scene.size()<<"\t"<<std::fixed
                 <<std::setprecision(2)<<live<<"\t"<<staging<<"\t"<<ms<<"\n";
        if(!withinLimits(b,q)||staging>(q==1?310.:550.))++invalid;
    }
    return invalid!=0;
}
