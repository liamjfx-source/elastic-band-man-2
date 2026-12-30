#include "Finish.h"
#include "Stage/BTEMount.h"
#include <set>
using namespace bte;
using namespace bte::art;
namespace {
uint64_t vertices=0,triangles=0,poses=0,batches=0,movingPeak=0;
int failures=0;
void need(bool condition,const std::string& s){
    if(condition)return;
    if(++failures<35)std::cerr<<"Production: "<<s<<"\n";
}
void asset(const SetPieces& set,bool moving,int tier){
    auto b=budget(set);
    if(!moving){
        vertices+=b.vertices;triangles+=b.triangles;batches+=b.batches;
        need(withinLimits(b,tier),"outside live stage bounds");
    }else{
        movingPeak=std::max<uint64_t>(movingPeak,b.vertices);
        need(withinLimits(b,tier,true),"moving contact art over budget");
    }
    for(const auto& piece:set){
        need(!piece.name.empty(),"unlabelled assembly");
        for(auto& [coat,mesh]:piece.sections){
            need(coat<Finish::Count&&!mesh.indices.empty()&&mesh.indices.size()%3==0,"empty surface "+piece.name);
            for(auto i:mesh.indices)if(i>=mesh.vertices.size())need(false,"unbound mesh vertex "+piece.name);
            for(const auto& v:mesh.vertices){
                if(!v.p.finite()||!v.n.finite()||!v.t.finite()||!std::isfinite(v.u)||!std::isfinite(v.v)
                   ||v.p.len2()>3000.*3000.||std::abs(v.n.len2()-1.)>.02||std::abs(v.t.len2()-1.)>.02){
                    need(false,"bad vertex frame "+piece.name+" style "+std::to_string(index(coat))+
                        " at "+std::to_string(v.p.x)+","+std::to_string(v.p.y)+","+std::to_string(v.p.z));
                    break;
                }
            }
        }
        for(auto& l:piece.lights)
            need(l.at.finite()&&l.direction.finite()&&l.lumens>0&&l.range>0,"light "+piece.name);
    }
}
void animate(const SetPieces& set,const Cue& c){
    for(auto& g:set)if(g.animate){
        auto t=g.animate(c);
        auto axes=t.basis;
        if(!t.at.finite()||!std::isfinite(t.scale)||t.scale<0.||t.scale>10.||
           std::abs(axes.x.cross(axes.y).dot(axes.z)-1.)>1.e-5)
            need(false,"bad transform "+g.name);
        ++poses;
    }
}
}
int main(){
    int frames=0;
    std::set<int> live;
    for(int q:{1,2}){
        run::EndToEnd r;r.continuous=true;
        Production production;
        int prev=-99;
        SetPieces changes;
        auto sample=[&](run::Player& p){
            int code=p.s().intro()?-1:index(p.s().room());
            if(prev!=code){
                live.insert(code);prev=code;
                if(code<0)production.prologue(q);
                else production.build(p.s().room(),q);
                auto& set=production.scene;auto b=budget(set);
                std::cout<<"tier="<<q<<" scene="<<(code<0?"Prologue":names[code])<<" vertices="<<b.vertices
                         <<" tris="<<b.triangles<<" batches="<<b.batches<<" lights="<<b.lights
                         <<" moving="<<b.dynamic<<"\n"<<std::flush;
                asset(set,false,q);
                int liveFeeds=0,bulbs=0;
                for(auto& part:set){
                    liveFeeds+=int(part.sections.count(Finish::TV));
                    if(part.name=="Bridge signal on monitor"){
                        ++bulbs;
                        auto quiet=part.animate({p.s(),{},.2,true});
                        need(quiet.scale==1.&&part.animate({p.s(),{},5.5,true}).scale==1.,
                             "reduced motion must keep the three lights steady");
                        auto strong=part.animate({p.s(),{},.8+1.6*(bulbs-1),false});
                        need(strong.scale>.99&&part.animate({p.s(),{},5.5,false}).scale<.5,
                             "each of the three lights needs its own beat");
                    }
                    part.sections.clear();
                }
                need(liveFeeds==(code<0?1:0),"a live image must never be carried into play");
                need(bulbs==(code==index(Room::Chamber)?3:0),"missing chamber signal after the film");
            }
            auto cue=cueFor(p.w,.31);
            animate(production.scene,cue);
            production.moving(p.w,changes,q);
            asset(changes,true,q);
            animate(changes,cue);
            ++frames;
        };
        r.capture=sample;
        r.lab(false,q==1);r.collector();
        if(q==1)r.street();else r.skyline();
        r.bridge();r.home();
        production.build(Room::Training,q);asset(production.scene,false,q);live.insert(index(Room::Training));
    }
    need(live.size()==rooms+1,"incomplete camera route");
    std::cout<<"Production frames "<<frames<<", animated evaluations "<<poses<<", source vertices across both tiers "
             <<vertices<<", triangles "<<triangles<<", total sections "<<batches<<", moving peak "<<movingPeak
             <<", invalid checks "<<failures<<"\n";
    return failures?1:0;
}
