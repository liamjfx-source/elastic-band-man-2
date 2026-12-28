#include "RailEntry.h"
#include "RailData.h"
#include "RailMotion.h"
#include "RailProtection.h"
#include "R48SurfaceFormat.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace EBMRailEntry;
using namespace EBMAlpine;
int checks=0;
void test(bool condition,const char* note)
{
    ++checks;
    if(!condition){std::fprintf(stderr,"Entry check failed: %s\n",note);std::exit(1);}
}

void gate()
{
    constexpr Evidence ok{true,true,true,true,true,true,true,true};
    for(auto member:{&Evidence::placed,&Evidence::controller,&Evidence::platform,&Evidence::walking,
                     &Evidence::collision,&Evidence::support,&Evidence::camera,&Evidence::character})
    {
        Gate g;
        test(g.canPlace(),"new player");
        test(g.sample(.01,ok)==Status::Pending,"unplaced cannot start");
        g.placed=true;
        test(!g.canPlace(),"no second position change");
        Evidence no=ok;
        no.*member=false;
        test(g.sample(42.,no)==Status::Pending,"shader hitch");
        for(int i=0;i<20;++i)
        {
            test(g.sample(.016,ok)==Status::Pending,"first contact");
            test(g.sample(.016,ok)==Status::Pending,"second contact");
            test(g.sample(.016,no)==Status::Pending && !g.stable,"reset contact");
        }
        test(g.sample(.016,ok)==Status::Pending,"first settled");
        test(g.sample(.016,ok)==Status::Pending,"second settled");
        test(g.sample(.016,ok)==Status::Ready,"third settled");
        test(!g.canPlace() && g.sample(.016,no)==Status::Ready,"never restart during play");
        Gate blocked;
        blocked.placed=true;
        for(int i=0;i<31;++i)test(blocked.sample(.25,no)==Status::Pending,"bounded wait");
        test(blocked.sample(.25,no)==Status::Failed,"give an explicit error");
        test(blocked.sample(.25,ok)==Status::Failed && !blocked.canPlace(),"no forced respawn");
    }
}

void origin(const char* path)
{
    const auto route=EBMRailData::makeLine();
    test(route.ready,"approved profile");
    const double lift=height(true);
    test(lift==280000. && height(false)==0.,"isolated datum");
    std::ifstream f(path,std::ios::binary);
    test(static_cast<bool>(f),"trial terrain");
    std::vector<unsigned char> bytes(std::istreambuf_iterator<char>{f},{});
    R48Surface::Data data;
    test(data.decode(bytes.data(),bytes.size()),"valid mesh");
    for(const auto& v:data.vertices)
        test(v.z+lift>0. && v.z+lift-lift==v.z,"operating ground above zero");
    for(const auto& b:EBMRailData::buildStructures())
        test(b.z+lift-b.height*.5>0.,"no negative approach, structure or platform");
    for(int i=0;i<NumStations;++i)
    {
        const auto stop=route.station(i);
        for(double x:{-485.,485.})for(double y:{310.,360.,425.})
        {
            const auto deck=stop.platform(x,y);
            for(double half:{85.,88.,90.,100.,110.,124.})
            {
                const double z=spawn(deck.z,half,true);
                test(z-half>0. && std::abs((z-half)-(deck.z+lift)-platformGap)<1.e-7,"footing");
                test(spawn(deck.z,half,false)==deck.z+110.,"standard entry");
            }
        }
    }
    using namespace EBMRailMotion;
    Guide geometry;
    test(geometry.fit(route),"fit");
    Rig gear;
    for(double d=route.stop.front();d<route.stop.back();d+=100.)
    {
        test(gear.set(route,geometry,d,0.),"rig");
        const auto centre=route.at(d);
        auto actor=centre;
        actor.z+=lift;
        test(actor.z>0. && std::abs(actor.z*.01-(2800.+centre.z*.01))<1.e-7,"height display");
        for(const auto& part:gear.parts)
        {
            const double worldZ=part.pose.point.z+lift;
            test(worldZ>0. && std::abs((worldZ-actor.z)-(part.pose.point.z-centre.z))<1.e-6,"part offset");
        }
        actor.z-=lift;
        EBMRailProtection::Walker person{actor,38.,90.};
        test(EBMRailProtection::conflict(route,d,person),"local approach probe");
    }
}
} // namespace

int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    gate();
    origin(argv[1]);
    std::printf("PASS %d private entry, ground, platform and rolling pose checks\n",checks);
}
