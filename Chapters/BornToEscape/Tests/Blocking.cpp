#include "Finish.h"
#include "Stage/BTEStage.h"
#include "Core/BTEPerformance.h"
#include <iomanip>

using namespace bte;
using namespace bte::art;
namespace {
// Cast actual triangles from the authored camera. No hero mesh, automation of the
// private engine or substitutions — just the important sight lines into the set.
struct Patch {
    V a,b,c;
};
struct SightLines {
    struct Chunk {Box bounds;std::vector<Patch> surface;};
    std::vector<std::vector<Chunk>> patches;
    explicit SightLines(const SetPieces& set){
        for(auto& g:set){
            patches.emplace_back();
            for(auto& [style,m]:g.sections){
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
struct Rehearsal {
    int rays=0,failed=0;
    World w;
    Director d;
    void check(const SetPieces& set,const SightLines& scene,const Cue& cue,const Lens& lens,
               V point,const char* what,double margin,double t){
        V f=(lens.look-lens.eye).unit(),right=Z.cross(f).unit(),up=f.cross(right),to=point-lens.eye;
        double half=f.dot(to)*std::tan(lens.fov*.5*deg);
        double x=right.dot(to)/half, y=up.dot(to)/half*16./9.;
        std::string obstruction;
        double hit=scene.trace(lens.eye,point,set,cue,obstruction);
        ++rays;
        if(hit>margin||half<=.01||std::abs(x)>.94||std::abs(y)>.944){
            if(++failed<17)std::cerr<<what<<" at "<<t<<" screen "<<x<<","<<y
               <<" behind "<<obstruction<<" by "<<hit<<"m\n";
        }
    }
    void film(const SetPieces& set,const SightLines& scene,bool calm){
        w=World{};w.options.lowerMotion=calm;d.reset(w);
        for(int i=0;i<450;++i){
            if(i)w.advance(.1);
            d.track(w,.1);
            auto& lens=d.lens;auto c=cueFor(w,.55);auto t=c.t;
            auto line=[&](V p,const char* id,double space=.04){
                check(set,scene,c,lens,p,id,space,t);
            };
            if(c.film.cut==Cut::Reporter)line({234.889,0,1.625},"presenter",.027);
            if(c.film.cut==Cut::Assembly)line(chamberSpawn+Z*(1.381*(.853+.147*c.film.wake)),"assembly");
            if(c.film.cut==Cut::Hands){
                line(chamberSpawn+Z*1.449,"head");
                for(auto& part:set)if(part.name=="Open palm"){
                    auto hand=part.animate(c);
                    if(hand.scale>.6&&hand.at.y<-.41&&hand.at.x<2.&&c.film.tech>.94)
                        line(hand.point({0,0,.111}),"technician",.063);
                }
                auto actor=directCoil(w,d);
                if(actor.palm>.92)line(actor.reach[1],"reply");
            }
            if(c.film.cut==Cut::Order){
                for(auto& part:set)if(part.name=="Head"){
                    auto human=part.animate(c);
                    if(human.scale>.9&&human.at.x<1.5&&human.at.y>.5)
                        line(human.point({-.108,0,.018}),"Voss",.04);
                }
            }
            if(c.film.cut==Cut::Banner)for(double side:{-1.,1.})line({239.45,2.176*side,2.195},"banner",.115);
            if(c.film.cut==Cut::Monitor||c.film.cut==Cut::Shoulder)line(monitor,"monitor",.058);
        }
    }
};
}
int rehearse(int quality){
    Production master;master.prologue(quality);SightLines scene(master.scene);
    Rehearsal test;
    test.film(master.scene,scene,false);test.film(master.scene,scene,true);
    run::EndToEnd r;r.continuous=true;Director d;d.reset(r.w);
    Production people;people.build(Room::Bridge,quality);SightLines audience(people.scene);
    Production water;water.build(Room::Crossing,quality);SightLines channelCheck(water.scene);
    Production pursuit;pursuit.build(Room::Collector,quality);SightLines overCity(pursuit.scene);
    int swings=0,meeting=0,ship=0,flight=0;
    bool lightRelease=false;
    V lastHero{},lastEye{};Room prior=Room::Chamber;double lastTime=0.;
    double fastest=0;
    V last{};
    archive::Bytes arrival{};
    const V launch=origin(Room::Bridge)+cityMoor;
    const V land=origin(Room::Island)+islandMoor;
    r.check(distance(origin(Room::Crossing)+boatAt(0),launch)<.001&&
            distance(origin(Room::Crossing)+boatAt(1.),land)<.001,"exact moorings");
    r.check(distance(origin(Room::Crossing)+passenger(1.,firstStep),origin(Room::Island)+spawn(Room::Island))<.001,
            "step to jetty in world coordinates");
    r.capture=[&](run::Player& player){
        d.track(player.w,1./30.);
        auto& s=player.s();
        auto eye=d.lens.eye-origin(s.room());
        if(s.room()==Room::Collector&&s.hand.rig==Rig::Giant&&loaded(s.hand.mode)){
            r.check(eye.z>.148&&eye.z<5.8,"giant boom above floor");
            if(!lightRelease&&s.hand.mode==Work::Drawing&&s.hand.draw>.739&&s.hand.draw<.8){
                auto minimum=player.w;
                auto low=minimum.preview();
                r.check(low.allowed&&low.time<2.433&&minimum.act({Action::Loose}),"safe lower launch");
                auto director=d;
                bool through=false;
                for(int j=0;j<80&&minimum.state().room()==Room::Collector;++j){
                    auto& motion=minimum.state().pose;
                    auto centre=origin(Room::Collector)+minimum.state().pos;
                    if(motion.elapsed>.014)test.check(pursuit.scene,overCity,cueFor(minimum),director.lens,
                                        centre+Z*1.442,"lower launch",.051,motion.elapsed);
                    const V head=centre+Z*1.681;
                    if(head.z>7.1&&centre.z<=7.)through=true;
                    minimum.advance(1./30.);director.track(minimum,1./30.);
                }
                r.check(through&&minimum.state().room()==Room::Pursuit&&
                    distance(low.first.centre+origin(Room::Collector),origin(Room::Pursuit)+minimum.state().pos)<.001,
                    "low endpoint matches the roof");
                lightRelease=true;
            }
            ++swings;
        }
        V worldFeet=origin(s.room())+s.pos;
        if(s.pose.motion==Motion::Giant){
            auto location=worldFeet+Z*1.442;
            test.check(pursuit.scene,overCity,cueFor(player.w),d.lens,location,"launch",.051,s.pose.elapsed);
            ++flight;
        }
        if(prior==Room::Collector&&s.room()==Room::Pursuit){
            r.check(s.clock.elapsed>=lastTime&&s.clock.elapsed-lastTime<.042,"continuous scenery clock");
            r.check(distance(worldFeet,lastHero)<.67,"same landing surface");
            r.check(distance(lastEye,d.lens.eye)<1.6,"camera stays with the player on impact");
        }
        if(prior==Room::Pursuit&&s.room()==Room::Bridge)
            r.check(distance(lastHero,worldFeet)<.202,"bridge preserves lane");
        prior=s.room();lastHero=worldFeet;lastEye=d.lens.eye;lastTime=s.clock.elapsed;
        if(s.room()==Room::Crossing){
            double q=s.clock.travel;
            auto c=cueFor(player.w);
            V boat=boatAt(q);
            if(ship==0||ship==352||ship==800){
                World viaSkip=player.w;Director pad;pad.reset(viaSkip);
                Input skip{};skip.device=Device(ship==0?0:ship==352?1:2);skip.hold(Button::Skip);
                pad.drive(viaSkip,skip,.017);
                auto bytes=archive::encode(viaSkip.snapshot(),1);
                if(!ship)arrival=bytes;
                r.check(viaSkip.state().room()==Room::Island&&!bytes.empty()&&bytes==arrival,"voyage skip and save");
                World reload;
                r.check(reload.resume(player.w.snapshot())&&reload.state().room()==Room::Crossing&&
                    distance(reload.state().pos,firstStep)<.001,"safe boarding after relaunch");
            }
            if(ship>0)fastest=std::max(fastest,horizontal(boat,last)*30.);
            last=boat;
            {
                auto base=origin(Room::Crossing);
                auto head=s.pos+base+Z*(q>.14&&q<.929?1.119:1.329);
                test.check(water.scene,channelCheck,c,d.lens,head,"passenger",.059,q);
                auto still=player.w;still.options.lowerMotion=true;
                Director quiet;quiet.track(still);
                test.check(water.scene,channelCheck,cueFor(still),quiet.lens,head,"calm",.059,q);
            }
            if(q>.165&&q<.89){
                V keel=boat+origin(Room::Crossing);
                for(auto& part:water.scene)if(part.name=="Arthur's clinker boat")
                    r.check(distance(part.animate(c).at,keel)<1.e-6,"hull and passenger clock");
                r.check(distance(s.pos-boat,cushion.spun(boatYaw(q)))<1.e-6,"passenger stays on thwart");
            }
            ++ship;
        }
        if(s.room()==Room::Bridge&&s.p.met&&!s.p.offer&&s.pos.x<17.4){
            r.check(eye.x>14.&&eye.z>1.,"camera follows through opening crowd");
            if(meeting%4==0){
                auto c=cueFor(player.w);
                for(auto& part:people.scene)if(part.name=="Head"){
                    auto h=part.animate(c);
                    if(h.scale>.1)test.check(people.scene,audience,c,d.lens,h.point({-.116,0,.014}),"Arthur",.052,s.clock.wave);
                }
            }
            ++meeting;
        }
    };
    r.lab(false,false);r.collector();r.skyline();r.bridge();
    r.check(ship>800&&swings>10&&flight>70&&lightRelease&&meeting>4&&test.rays>410,"sight sample coverage");
    r.check(fastest<9.48,"speed bound");
    r.check(arrival==archive::encode(r.w.snapshot(),1),"identical skip and arrival saves");
    std::cout<<"Voyage "<<ship<<" samples, max horizontal speed "<<fastest<<" m/s, skip aligned\n";
    std::cout<<"Camera checks "<<test.rays<<" set sight lines, "<<swings
             <<" loaded giant, "<<flight<<" flight, "<<meeting<<" meeting, failures "<<test.failed<<"\n";
    return test.failed!=0;
}
int main(){return rehearse(1)+rehearse(2);}
