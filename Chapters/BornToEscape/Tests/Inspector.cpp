#include "Finish.h"
#include <iomanip>
#include "Stage/BTEStage.h"
#include "Stage/BTETesting.h"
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
void dump(const char* path,const SetPieces& scene,const Cue& cue,V offset={}){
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
                V p=xf.point(v.p)-offset,n=xf.basis.turn(v.n);uint32_t c=v.rgb;
                verts.push_back({{float(p.x),float(p.y),float(p.z)},
                    {float(n.x),float(n.y),float(n.z)},{float(v.u),float(v.v)},
                    {float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f,float(index(style))}});
            }
            auto& target=style==Finish::Glass||style==Finish::Beam?transparent:indices;
            for(uint32_t i:mesh.indices)target.push_back(i+base);
        }
        for(const auto& light:group.lights){
            auto at=xf.point(light.at)-offset,dir=xf.basis.turn(light.direction);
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
void keypoints(){
    std::ofstream lenses("PortableBuild/views.tsv");
    lenses<<std::setprecision(8);
    run::EndToEnd r;r.continuous=true;
    Production art;std::string prior="";
    Director d;d.reset(r.w);
    auto image=[&](std::string name,const World& w){
        art.scene.clear();
        if(w.state().intro())art.prologue();else art.build(w.state().room());
        SetPieces moving;art.moving(w,moving);
        for(auto& g:moving)art.scene.push_back(std::move(g));
        V p=origin(w.state().room());
        auto lens=d.lens;
        if(name=="news"){
            dump("PortableBuild/feed.mesh",art.scene,cueFor(w,.76),p);
            const auto& a=broadcastLens;
            V eye=a.eye-p,look=a.look-p;
            lenses<<"feed\t"<<eye.x<<"\t"<<eye.y<<"\t"<<eye.z<<"\t"<<look.x<<"\t"
                  <<look.y<<"\t"<<look.z<<"\t"<<a.fov<<"\n";
        }
        dump(("PortableBuild/"+name+".mesh").c_str(),art.scene,cueFor(w,.34),p);
        auto tab=[&](V x){lenses<<"\t"<<x.x<<"\t"<<x.y<<"\t"<<x.z;};
        double dawn=w.state().room()==Room::Island?1.:w.state().room()==Room::Crossing?firstLight(w.state().clock.travel):0.;
        lenses<<name;tab(lens.eye-p);tab(lens.look-p);lenses<<"\t"<<lens.fov<<"\t"<<dawn<<"\n";
    };
    auto at=[&](const char* name,bool now){if(now&&prior!=name){image(name,r.w);prior=name;}};
    r.capture=[&](run::Player& player){
        auto& s=player.s();auto& p=s.p;auto& c=s.clock;
        d.track(player.w,1./30.);
        if(s.intro()){
            const double t=s.movie;
            for(auto point:std::vector<std::pair<double,const char*>>{
                {1.04,"storm"},{3.45,"swing"},{5.34,"reporter"},{8.1,"assembly"},{11.12,"winding"},
                {16.8,"greeting"},{19.8,"answer"},{23.68,"order"},{28.83,"march"},{33.48,"signal"},
                {37.14,"banner"},{39.05,"television"},{40.9,"news"},{43.41,"return"}})
                at(point.second,t>=point.first&&t<point.first+.05);
            return;
        }
        switch(s.room()){
        case Room::Chamber:at("slot",!p.free&&s.mech(Rig::Cuff).stops==0&&s.mech(Rig::Cuff).tied);break;
        case Room::Workshop:at("camera",s.down(Camera::Door)&&s.p.eyes[0].spin>1.42);break;
        case Room::Press:at("press",s.mech(Rig::West).stops==1&&s.mech(Rig::East).fires==1&&c.cart>.971);break;
        case Room::Laser:at("laser",s.safe(Rig::Laser)&&s.pos.x>3.72);break;
        case Room::Fan:at("fan",s.safe(Rig::Blower)&&s.pos.x>5.01);break;
        case Room::Flood:at("flood",c.water>.861);break;
        case Room::Current:at("current",s.safe(Rig::Platform)&&s.pos.x>2.74);break;
        case Room::Furnace:at("furnace",s.pos.x>1.4);break;
        case Room::Lift:at("lift",s.pos.z>2.47);break;
        case Room::Archive:at("records",p.archive);break;
        case Room::Collector:
            if(p.boss.phase==Boss::Exposed&&p.boss.stage==0)at("plug",true);
            else if(p.boss.phase==Boss::NetOut&&!p.boss.stage&&p.boss.clock>.47)at("net",true);
            else if(s.hand.rig==Rig::Giant&&s.hand.draw>.941)at("giant",true);
            else if(s.pose.motion==Motion::Giant&&s.pose.elapsed>1.03)at("rooflight",true);
            break;
        case Room::Pursuit:
            if(s.pos.x<7.)at("chase",s.pos.x>4.);
            if(s.pos.x>20.)at("pursuit",s.pos.x>23.37);
            break;
        case Room::Bridge:
            if(!p.joined)at("cables",s.pos.x>3.87);
            if(p.joined&&!p.met)at("bravo",c.crowd>.975);
            if(p.met&&!p.waved)at("welcome",c.wave>.88);
            break;
        case Room::Crossing:
            if(c.travel<.13)at("embark",c.travel>.093);
            else if(c.travel<.32)at("leaving",c.travel>.285);
            else if(c.travel<.57)at("atsea",c.travel>.472);
            else if(c.travel<.74)at("point",c.travel>.709);
            else if(c.travel<.946)at("ashore",c.travel>.906);
            else at("arrival",c.travel>.974);
            break;
        case Room::Island:
            if(!p.home.owned)at("cove",s.pos.x>4.121);
            else if(s.resting())at("sleep",c.rest<3.08);
            else if(p.home.chest&&p.home.stash)at("camp",true);
            break;
        default:break;
        }
    };
    r.lab(false,true);r.collector();r.skyline();r.bridge();r.home();r.wait(3.15);
}
int main(int argc,char** argv){
    if(argc==2&&std::string(argv[1])=="route"){keypoints();return 0;}
    run::Player player;auto& w=player.w;
    {
        SetPieces set;Mill lab(set);
        World practice;practice.act({Action::Skip});
        gym(lab);
        dump("PortableBuild/training.mesh",set,cueFor(practice));
    }
    for(bool back:{false,true}){
        SetPieces set;Mill prop(set);
        testhall::print(prop,{},true);
        Play s{};s.movie=duration;s.p.room=Room::Archive;
        s.clock.photoTurn=double(back);s.clock.showSketch=back;
        dump(back?"PortableBuild/sketch.mesh":"PortableBuild/photo.mesh",set,{s});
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
