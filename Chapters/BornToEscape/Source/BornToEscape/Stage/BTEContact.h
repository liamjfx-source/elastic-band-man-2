#pragma once
#include "BTEFoundry.h"

namespace bte::art {
// Live contact geometry alone keeps one prior frame. Never compare a raw
// Vertex buffer with memcmp (padding), or use a lossy fingerprint. The
// section's winding and material slot are both part of its topology.
struct Upload {
    bool replace=false;
    uint32_t vertices=0;
    bool changed(Finish finish)const{return (vertices&(1u<<index(finish)))!=0;}
};
static_assert(finishes<=32);
inline bool identical(V a,V b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
inline bool identical(const Vertex& a,const Vertex& b){
    return identical(a.p,b.p)&&identical(a.n,b.n)&&identical(a.t,b.t)&&
           a.rgb==b.rgb&&a.u==b.u&&a.v==b.v;
}
inline Upload contactUpload(const Group* last,const Group& now){
    if(!last||last->sections.size()!=now.sections.size()||last->casts!=now.casts)return {true,0};
    Upload result{};
    auto was=last->sections.begin();
    for(auto& [finish,mesh]:now.sections){
        const auto& prior=was->second;
        if(was->first!=finish||prior.indices!=mesh.indices||
           prior.vertices.size()!=mesh.vertices.size()||mesh.indices.empty())return {true,0};
        for(size_t k=0;k<mesh.vertices.size();++k)if(!identical(prior.vertices[k],mesh.vertices[k])){
            result.vertices|=1u<<index(finish);
            break;
        }
        ++was;
    }
    return result;
}
}
