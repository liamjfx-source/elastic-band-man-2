#pragma once
#include "Stage/BTEStage.h"
namespace bte::art {
// Cast actual triangles from the authored camera. No hero mesh, automation of the
// private engine or substitutions — just the important sight lines into the set.
struct Patch {
    V a,b,c;
};
struct SightLines {
    struct Chunk {Box bounds;std::vector<Patch> surface;};
    std::vector<std::vector<Chunk>> patches;
    explicit SightLines(const SetPieces& set){
        for(auto& group:set){
            patches.emplace_back();
            // A 2–6 mm raindrop crossing a sight line is weather. Keep
            // railings, nets, metalwork, bodies and all opaque set pieces.
            if(group.name=="Rain")continue;
            for(auto& [style,m]:group.sections){
                if(style==Finish::Glass||style==Finish::Beam)continue;
                auto point=[&](uint32_t id){return m.vertices[id].p;};
                for(size_t i=0;i<m.indices.size();i+=3){
                    auto& list=patches.back();
                    if(i%384==0){V high{1e6,1e6,1e6};list.push_back({{high,-high},{}});}
                    auto& last=list.back();auto& r=last.bounds;
                    Patch p{point(m.indices[i]),point(m.indices[i+1]),point(m.indices[i+2])};
                    last.surface.push_back(p);
                    for(auto q:{p.a,p.b,p.c}){
                        r.low={std::min(r.low.x,q.x),std::min(r.low.y,q.y),std::min(r.low.z,q.z)};
                        r.high={std::max(r.high.x,q.x),std::max(r.high.y,q.y),std::max(r.high.z,q.z)};
                    }
                }
            }
        }
    }
    static double hit(V a,V b,const Patch& p){
        V e=p.b-p.a,f=p.c-p.a,n=e.cross(f),d=b-a;
        double det=n.dot(d);
        if(std::abs(det)<1.e-10)return 2.;
        double t=n.dot(p.a-a)/det;
        if(t<0.||t>1.)return 2.;
        V rel=a+d*t-p.a;
        double u=rel.cross(f).dot(n),v=e.cross(rel).dot(n);
        return (u>=0.&&v>=0.&&u+v<=n.len2())?t:2.;
    }
    static V local(Transform x,V p){
        auto q=p-x.at;
        return V{q.dot(x.basis.x),q.dot(x.basis.y),q.dot(x.basis.z)}/x.scale;
    }
    double trace(V eye,V target,const SetPieces& set,const Cue& cue,std::string& name)const{
        double fraction=1.;
        for(size_t k=0;k<set.size();++k){
            const auto& part=set[k];
            auto xf=part.animate?part.animate(cue):Transform{};
            if(xf.scale<.001)continue;
            V a=local(xf,eye),b=local(xf,target);
            for(auto& f:patches[k]){
                if(!slab(a,b,f.bounds))continue;
                for(auto& p:f.surface){
                    auto t=hit(a,b,p);
                    if(t<fraction){fraction=t;name=part.name;}
                }
            }
        }
        return (1.-fraction)*distance(eye,target);
    }
};
}
