#include "BTEMount.h"
#include "../Core/BTEEncounters.h"
#include <iterator>
namespace bte::art {
void placeAll(SetPieces& into,SetPieces&& local,V shift){
    into.reserve(into.size()+local.size());
    for(auto& group:local){
        if(group.animate){
            group.animate=[move=std::move(group.animate),shift](const Cue& c){
                auto xf=move(c);xf.at+=shift;return xf;
            };
        }else{
            for(auto& [key,mesh]:group.sections)for(auto& v:mesh.vertices)v.p+=shift;
            for(auto& light:group.lights)light.at+=shift;
        }
        into.push_back(std::move(group));
    }
}
void compress(SetPieces& parts){
    // Cost is by finish and moving assembly, never per screw or per poster.
    SetPieces result;
    result.resize(2);result[0].name="Scenery";result[1].name="Sky and signals";result[1].casts=false;
    // Pre-size combined finishes once. Appending incrementally can double the
    // largest arrays while an outgoing room is still in the render queue.
    struct Sizes {size_t v=0,i=0,n=0;};
    Sizes sizes[2][finishes]{};
    for(auto& part:parts)if(!part.animate)for(auto& [key,mesh]:part.sections){
        auto& s=sizes[part.casts?0:1][index(key)];
        s.v+=mesh.vertices.size();s.i+=mesh.indices.size();++s.n;
    }
    for(auto& part:parts){
        if(part.animate){result.push_back(std::move(part));continue;}
        auto& merged=result[part.casts?0:1];
        for(auto& [key,mesh]:part.sections){
            auto& out=merged.sections[key];
            auto& s=sizes[part.casts?0:1][index(key)];
            if(s.n==1){out=std::move(mesh);continue;}
            if(out.vertices.empty()){out.vertices.reserve(s.v);out.indices.reserve(s.i);}
            auto indexBase=uint32_t(out.vertices.size());
            out.vertices.insert(out.vertices.end(),mesh.vertices.begin(),mesh.vertices.end());
            for(auto i:mesh.indices)out.indices.push_back(i+indexBase);
            mesh=Mesh{};
        }
        merged.lights.insert(merged.lights.end(),part.lights.begin(),part.lights.end());
    }
    std::erase_if(result,[](const Group& item){return item.sections.empty()&&item.lights.empty()&&!item.animate;});
    parts=std::move(result);
}
void Production::build(Room where,int quality){
    scene.clear();room=where;
    if(where==Room::Pursuit)where=Room::Collector;
    Mill m(scene,"Room",quality);
    if(index(where)<=index(Room::Collector))architecture(m,where);
    switch(where){
    case Room::Training:gym(m);break;
    case Room::Chamber:chamber(m);break;
    case Room::Workshop:atelier(m);watchman(m,Camera::Door);break;
    case Room::Collector:sentinel(m);break;
    case Room::Pursuit:break;
    case Room::Bridge:suspension(m);protest(m,false);terminal(m);break;
    case Room::Crossing:crossing(m);break;
    case Room::Island:shore(m,where);break;
    default:gallery(m,where);equipment(m,where);break;
    }
    if(where==Room::Collector||where==Room::Pursuit||where==Room::Bridge||where==Room::Crossing)
        weather(m,where);
    SetPieces whole;
    compress(scene);
    placeAll(whole,std::move(scene),origin(where));
    if(where==Room::Collector){
        SetPieces city;Mill roof(city,"Rooftop pursuit",quality);
        cityChase(roof);weather(roof,Room::Pursuit);compress(city);
        placeAll(whole,std::move(city),origin(Room::Pursuit));
    }
    scene=std::move(whole);
}
void Production::prologue(int quality){
    scene.clear();room=Room::Chamber;
    Mill lab(scene,"Experiment zero",quality);
    architecture(lab,Room::Chamber);chamber(lab,true);labCast(lab);
    // Give each film set its own culling bounds.
    compress(scene);
    SetPieces city;
    Mill sky(city,"Rain over Calderwick",quality);
    skyline(sky,4);weather(sky,Room::Pursuit);
    compress(city);
    placeAll(scene,std::move(city),origin(Set::Skyline));
    SetPieces bridge;
    Mill crowd(bridge,"Report from the bridge",quality);
    suspension(crowd,false);protest(crowd,true);
    compress(bridge);
    placeAll(scene,std::move(bridge),origin(Set::Bridge));
}
void Production::moving(const World& w,SetPieces& parts,int quality)const{
    parts.clear();
    SetPieces local;
    Mill details(local,"Live contact",quality);
    const Play& s=w.state();
    const Room live=s.room();
    if(!s.intro()){
        animated(details,w);
        if(live==Room::Collector)sentinelEffects(details,w);
        else if(live==Room::Island||live==Room::Crossing)islandEffects(details,w);
        else if(live==Room::Bridge)audience(details,w);
        else if(live>=Room::Press&&live<=Room::Pursuit)escapeEffects(details,w);
    }
    if(s.intro())broadcast(details,w);
    if(local.size()>1)compress(local);
    placeAll(parts,std::move(local),origin(live));
}
}
