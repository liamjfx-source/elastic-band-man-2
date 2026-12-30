#include "Player.h"
#include "Stage/BTEStage.h"
#include <iostream>
using namespace bte;
using namespace bte::art;
namespace {
struct Packed {float xyz[3],norm[3],uv[2],rgba[4];};
struct PackedLamp {float xyz[3],w,rgb[3],range,dir[3],angle;};
template<class T>void stream(std::ofstream& out,const std::vector<T>& values){
    uint32_t count=uint32_t(values.size());
    out.write(reinterpret_cast<const char*>(&count),4);
    out.write(reinterpret_cast<const char*>(values.data()),sizeof(T)*count);
}
void dump(const char* path,const SetPieces& scene,const Cue& cue){
    std::ofstream out(path,std::ios::binary);
    if(!out)throw std::runtime_error("Choose a writable development output");
    std::vector<Packed> verts;
    std::vector<uint32_t> indices,transparent;
    std::vector<PackedLamp> lamps;
    for(const auto& group:scene){
        auto xf=group.animate?group.animate(cue):Transform{};
        if(xf.scale<.001)continue;
        for(auto& [style,mesh]:group.sections){
            auto base=uint32_t(verts.size());
            for(const auto& v:mesh.vertices){
                V p=xf.point(v.p),n=xf.basis.turn(v.n);uint32_t c=v.rgb;
                verts.push_back({{float(p.x),float(p.y),float(p.z)},
                    {float(n.x),float(n.y),float(n.z)},{float(v.u),float(v.v)},
                    {float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f,float(index(style))}});
            }
            auto& target=style==Finish::Glass||style==Finish::Beam?transparent:indices;
            for(uint32_t i:mesh.indices)target.push_back(i+base);
        }
        for(const auto& light:group.lights){
            auto at=xf.point(light.at),dir=xf.basis.turn(light.direction);
            auto c=light.tint;
            lamps.push_back({{float(at.x),float(at.y),float(at.z)},float(light.lumens),
                {float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f},
                float(light.range),{float(dir.x),float(dir.y),float(dir.z)},
                float(std::cos(light.cone*deg))});
        }
    }
    stream(out,verts);stream(out,indices);stream(out,transparent);stream(out,lamps);
    auto b=budget(scene);
    std::cout<<path<<" v="<<b.vertices<<" triangles="<<b.triangles<<" batches="<<b.batches
             <<" dynamic="<<b.dynamic<<" lights="<<b.lights<<"\n";
}
}
int main(){
    run::Player player;auto& w=player.w;
    {
        SetPieces set;Mill lab(set);
        World practice;practice.act({Action::Skip});
        gym(lab);
        dump("PortableBuild/training.mesh",set,cueFor(practice));
    }
    for(Room r:{Room::Chamber,Room::Workshop}){
        SetPieces scene;Mill m(scene);
        architecture(m,r);
        if(r==Room::Chamber){
            player.key(Action::Skip);chamber(m);
            player.use(Kind::Vice);player.use(Kind::Spool);player.knot(Rig::Cuff);
            animated(m,w);dump("PortableBuild/glass.mesh",scene,cueFor(w));
        }else{
            player.w=World{};player.opening(true);player.go(2.08,0.);
            player.use(Kind::Drawer,.49);player.use(Kind::Balls);player.knot(Rig::Bench);
            player.use({Kind::Sling,Rig::Bench});player.key(Action::Draw,1.21);player.key(Action::Assist);
            atelier(m);watchman(m,Camera::Door);animated(m,w);
            dump("PortableBuild/bench.mesh",scene,cueFor(w));
        }
    }
}
