#include "Finish.h"
#include "Stage/BTEMount.h"
#include "Stage/BTEContact.h"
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
struct StreamTest {
    SetPieces prior;
    uint64_t unchanged=0,topology=0,deforms=0,avoided=0,totalVertices=0;
    void take(SetPieces& changes){
        for(size_t i=0;i<changes.size();++i){
            const auto& now=changes[i];
            const Group* old=i<prior.size()?&prior[i]:nullptr;
            const auto plan=contactUpload(old,now);
            size_t n=0;
            for(const auto& [finish,data]:now.sections){
                totalVertices+=data.vertices.size();++n;
                if(plan.replace){++topology;continue;}
                auto& source=old->sections.at(finish);
                need(source.indices==data.indices&&source.vertices.size()==data.vertices.size(),"stale indices");
                if(plan.changed(finish))++deforms;
                else{
                    ++unchanged;avoided+=data.vertices.size();
                    for(size_t j=0;j<data.vertices.size();++j){
                        const auto& a=source.vertices[j];const auto& b=data.vertices[j];
                        if(a.p.x!=b.p.x||a.p.y!=b.p.y||a.p.z!=b.p.z||a.n.x!=b.n.x||a.n.y!=b.n.y||a.n.z!=b.n.z||
                           a.t.x!=b.t.x||a.t.y!=b.t.y||a.t.z!=b.t.z||a.u!=b.u||a.v!=b.v||a.rgb!=b.rgb){
                            need(false,"stale contact payload");break;
                        }
                    }
                }
            }
            if(!plan.replace)need(old&&n==old->sections.size()&&old->casts==now.casts,"stale section list");
        }
        changes.swap(prior);
    }
    void edges(){
        Group a{};auto& item=a.sections[Finish::Lacquer];
        item.vertices.resize(3,Vertex{{},{},{},0,0,0});item.indices={0,1,2};
        auto b=a;
        need(contactUpload(nullptr,b).replace,"cold mount");
        need(!contactUpload(&a,b).replace&&!contactUpload(&a,b).vertices,"identical upload skipped");
        b.sections.begin()->second.indices={0,2,1};
        need(contactUpload(&a,b).replace,"same size winding change");
        b=a;b.casts=!a.casts;need(contactUpload(&a,b).replace,"shadow flip");
        b=a;b.sections.clear();b.sections[Finish::Rubber]=item;
        need(contactUpload(&a,b).replace,"same count material substitution");
        b.sections.clear();need(contactUpload(&a,b).replace,"mesh removed");
        b=a;b.sections.begin()->second.vertices.pop_back();
        need(contactUpload(&a,b).replace,"vertex removal");
        for(int i=0;i<6;++i){
            b=a;auto& v=b.sections.begin()->second.vertices[2];
            switch(i){
            case 0:v.p.x+=1.e-11;break;
            case 1:v.n.y+=1.e-11;break;
            case 2:v.t.z+=1.e-11;break;
            case 3:v.u+=1.e-11;break;
            case 4:v.v+=1.e-11;break;
            case 5:v.rgb+=1;break;
            }
            auto plan=contactUpload(&a,b);
            need(!plan.replace&&plan.changed(Finish::Lacquer)&&!plan.changed(Finish::Rubber),"live vertex channel");
        }
    }
};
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
    StreamTest stream;stream.edges();
    std::set<int> live;
    for(int q:{1,2}){
        run::EndToEnd r;r.continuous=true;
        Production production;
        int prev=-99;
        SetPieces changes;
        auto sample=[&](run::Player& p){
            int code=p.s().intro()?-1:index(p.s().room());
            if(prev!=code){
                live.insert(code);prev=code;stream.prior.clear();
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
            stream.take(changes);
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
    need(stream.unchanged&&stream.topology&&stream.deforms&&stream.avoided,"all upload modes");
    std::cout<<"Contact sections cold/changed topology "<<stream.topology<<", deformation "<<stream.deforms
             <<", unchanged "<<stream.unchanged<<", vertices skipped "<<stream.avoided<<"/"<<stream.totalVertices<<"\n";
    return failures?1:0;
}
