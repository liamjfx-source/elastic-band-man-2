#include "BTEMount.h"
#include "../Core/BTEEncounters.h"
#include <iterator>
namespace bte::art {
void placeAll(SetPieces& into,SetPieces&& local,V shift){
    into.reserve(into.size()+local.size());
    for(auto& g:local){
        if(g.animate){
            g.animate=[move=std::move(g.animate),shift](const Cue& c){
                auto xf=move(c);xf.at+=shift;return xf;
            };
        }else{
            for(auto& [key,mesh]:g.sections)for(auto& v:mesh.vertices)v.p+=shift;
            for(auto& light:g.lights)light.at+=shift;
        }
        into.push_back(std::move(g));
    }
}
void compress(SetPieces& parts){
    // Cost is by finish and moving assembly, never per screw or per poster.
    SetPieces result;
    result.resize(2);result[0].name="Scenery";result[1].name="Sky and signals";result[1].casts=false;
    for(auto& part:parts){
        if(part.animate){result.push_back(std::move(part));continue;}
        auto& merged=result[part.casts?0:1];
        for(auto& [key,mesh]:part.sections){
            auto& out=merged.sections[key];
            if(out.vertices.empty()){out=std::move(mesh);continue;}
            auto indexBase=uint32_t(out.vertices.size());
            out.vertices.insert(out.vertices.end(),mesh.vertices.begin(),mesh.vertices.end());
            for(auto i:mesh.indices)out.indices.push_back(i+indexBase);
        }
        merged.lights.insert(merged.lights.end(),part.lights.begin(),part.lights.end());
    }
    parts=std::move(result);
}
void Production::build(Room where,int quality){
    scene.clear();room=where;Mill m(scene,"Room",quality);
    if(index(where)<=index(Room::Collector))architecture(m,where);
    switch(where){
    case Room::Training:gym(m);break;
    case Room::Chamber:chamber(m);break;
    case Room::Workshop:atelier(m);watchman(m,Camera::Door);break;
    case Room::Collector:sentinel(m);break;
    case Room::Pursuit:cityChase(m);break;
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
    scene=std::move(whole);
}
void Production::prologue(int quality){
    scene.clear();room=Room::Chamber;
    Mill lab(scene,"Experiment zero",quality);
    architecture(lab,Room::Chamber);chamber(lab);labCast(lab);
    SetPieces city;
    Mill sky(city,"Rain over Calderwick",quality);
    skyline(sky,4);weather(sky,Room::Pursuit);
    placeAll(scene,std::move(city),origin(Set::Skyline));
    SetPieces bridge;
    Mill crowd(bridge,"Report from the bridge",quality);
    suspension(crowd);protest(crowd,true);
    placeAll(scene,std::move(bridge),origin(Set::Bridge));
    compress(scene);
}
void Production::moving(const World& w,SetPieces& parts,int quality)const{
    parts.clear();
    SetPieces local;
    Mill details(local,"Live contact",quality);
    const Play& s=w.state();
    if(!s.intro()){
        animated(details,w);
        if(room==Room::Collector)sentinelEffects(details,w);
        else if(room==Room::Island||room==Room::Crossing)islandEffects(details,w);
        else if(room==Room::Bridge)audience(details,w);
        else if(room>=Room::Press&&room<=Room::Pursuit)escapeEffects(details,w);
    }
    if(s.intro())broadcast(details,w);
    if(local.size()>1)compress(local);
    placeAll(parts,std::move(local),origin(room));
}
}
