#include "Pilot.h"
#include "SightLines.h"
#include "Core/BTEPerformance.h"
#include <memory>
#include <iomanip>
using namespace bte;
using namespace bte::art;
namespace {
struct Survey {
    int tier=2;
    Production set;
    std::unique_ptr<SightLines> scene;
    int count=0,blinded=0,blocked=0,lift=0,roll=0;
    double tallest=0.;
    bool blind=false,hidden=false;
    std::string last;
    double latest=-5.;
    void observe(run::Pilot& p){
        auto& s=p.s();
        if(s.intro())return;
        if(!scene||set.room!=s.room()){
            scene.reset();
            set.build(s.room(),tier);
            scene=std::make_unique<SightLines>(set.scene);
        }
        if(s.lesson.direction)++lift;
        auto cue=cueFor(p.w);
        auto& lens=p.d.lens;
        const double travel=s.clock.travel;
        const bool seated=s.room()==Room::Crossing&&travel>.14&&travel<.929;
        const bool rolling=s.pose.motion==Motion::Roll;
        auto hero=directCoil(p.w,p.d);
        V centre=hero.world()+Z*(seated?1.119:rolling?.696:1.30);
        if(rolling){
            ++roll;
            // Test the envelope from the approved 1.70 m height and an
            // additional sweep for the sole and ball around the pivot.
            double size=1.-.32*hero.tuck;
            double z=(.73+.12*hero.tuck)*size;
            double along=std::abs(std::sin(hero.somersault));
            double vertical=std::cos(hero.somersault);
            double extentX=.851*size*along+.288*std::abs(vertical);
            if(std::abs(s.pos.x-15.4)<.215+extentX){
                double high=z+std::max(z*-vertical,(1.70*size-z)*vertical)+.288*along;
                tallest=std::max(tallest,high);
            }
        }
        V forward=(lens.look-lens.eye).unit();
        V from=lens.eye+forward*.062;
        std::string nearName,heroName;
        double obstruction=scene->trace(from,lens.eye+forward*.429,set.scene,cue,nearName);
        double occlusion=scene->trace(from,centre,set.scene,cue,heroName);
        ++count;
        bool close=obstruction>.001;
        bool blockedHere=occlusion>.21&&distance(centre,lens.eye)>.68&&!s.resting();
        if(close)++blinded;
        if(blockedHere)++blocked;
        if((close||blockedHere)&&((close&&!blind)||(blockedHere&&!hidden)||last!=heroName||p.time-latest>.924)){
            V eye=lens.eye-origin(s.room()),q=s.pos;
            V hit=blockedHere?centre-origin(s.room())+(from-centre).unit()*occlusion:eye+forward*(.429-obstruction);
            std::cout<<std::fixed<<std::setprecision(2)<<p.time<<" "<<names[index(s.room())]
                <<" "<<q.x<<" "<<q.y<<" "<<q.z<<" eye "<<eye.x<<" "<<eye.y<<" "<<eye.z
                <<" at "<<hit.x<<" "<<hit.y<<" "<<hit.z<<" lens "<<obstruction<<" "<<nearName<<" actor "<<occlusion<<" "<<heroName<<"\n";
            last=heroName;latest=p.time;
        }
        blind=close;hidden=blockedHere;
    }
    bool complete(bool road){
        run::Pilot p;p.device=Device::Xbox;p.d.device=p.device;p.d.reset(p.w);
        p.practice=!road;
        p.observer=[&](run::Pilot& current){observe(current);};
        p.complete(road,road);
        std::cout<<"Camera path tier "<<tier<<" ticks "<<count<<" close "<<blinded
            <<" obstructed "<<blocked<<" in lift "<<lift
            <<" roll "<<roll<<" height "<<tallest<<"\n";
        return count>4000&&blinded==0&&blocked==0&&(road||(lift>139&&roll>15&&tallest<=1.276));
    }
};
}
int main(){
    bool ok=true;
    for(int q:{1,2})for(bool road:{true,false}){
        Survey survey;survey.tier=q;
        ok=survey.complete(road)&&ok;
    }
    return ok?0:1;
}
