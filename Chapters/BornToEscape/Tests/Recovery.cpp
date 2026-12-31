#include "Finish.h"
#include <filesystem>
#include <iterator>
using namespace run;
namespace fs=std::filesystem;
struct Safety:EndToEnd {
    void trial(Cause reason,V direction,double seconds){
        auto stage=s().room();
        auto safe=w.snapshot();
        for(int i=0;i<seconds*30&&s().trouble==Cause::None;++i)wait(1./30.,{direction,true});
        check(s().trouble==reason,"expected safe failure "+std::to_string(index(reason)));
        wait(1.25);
        check(s().active()&&s().room()==stage,"quick return");
        check(s().p.spare==safe.progress.spare&&s().p.ammo==safe.progress.ammo,"stock after recovery");
        reload("mistake");
        check(w.failures()>=1&&s().room()==stage,"attempt count");
    }
    void alarms(){
        World start=w;
        go(2.071,2.01);go(5.06,2.33,true);go(8.,.12,true);
        trial(Cause::Sighting,{},8.);
        w=start;
        go(2.09,0);use(K::Drawer,.57);use(K::Balls);use(K::Drawer,.55);go(2.49,0);knot(Rig::Bench);
        World ready=w;
        bool interrupted=false;
        for(int delay=0;delay<52&&!interrupted;++delay){
            auto run=ready;
            run.advance(.117*delay);
            if(!run.use({K::Sling,Rig::Bench})||!run.act({Action::Draw}))continue;
            run.advance(.724);
            if(!run.act({Action::Assist})||!run.act({Action::Loose})||!run.act({Action::Jump}))continue;
            bool pending=false;
            for(int i=0;i<157;++i){
                run.advance(tick,{X,true});
                const auto& w1=run.state().p.eyes[0];
                if(!w1.dead&&w1.alarm>0)pending=true;
                if(w1.dead&&pending){
                    check(w1.alarm==0&&w1.sightings==0,"cancel detection before alarm");
                    interrupted=true;break;
                }
            }
        }
        check(interrupted,"physical shot while camera is acquiring");
        w=start;
    }
    void improve(){
        cycleAudit=true;
        check(s().p.home.rested&&!w.get(K::Blueprint),"sleep before building second structure");
        go(14.1,-2.13);go(12.08,-2.871);use({K::Branch,2});
        go(13.71,-5.951);use({K::Branch,4});
        go(12.91,-1.866);use(K::Expand);
        check(s().p.home.expanded&&!w.use(K::Expand)&&s().p.home.timber==1,"stakes once");
        go(13.905,3.318);use(K::Blueprint);
        check(!w.use(K::Plank)&&!s().awningPreview&&!s().p.home.roofed,"no free upgrade");
        go(13.68,5.783);use({K::Branch,3});go(17.821,5.812);use({K::Branch,5});
        go(13.88,5.756);go(14.19,3.865);use(K::Blueprint);
        auto before=w.snapshot();
        check(!before.progress.home.roofed&&s().awningPreview,"preview only");
        key(Action::Cancel);
        check(!s().awningPreview&&s().p.home.timber==5,"cancel keeps lumber");
        use(K::Blueprint);reload("unconfirmed roof discarded");
        check(!s().awningPreview&&s().p.home.timber==5,"restart retains all five timber");
        go(14.246,-2.067);go(14.128,3.587);use(K::Blueprint);
        check(!w.get(K::Move)&&!w.get(K::Branch),"preview isolates other actions");
        use(K::Plank);
        auto after=s().p.home;
        check(after.roofed&&after.expanded&&after.used==10&&after.timber==1&&after.stash==1&&
              !w.use(K::Plank)&&!w.use(K::Blueprint)&&after.at.x==before.progress.home.at.x&&
              after.at.y==before.progress.home.at.y&&after.angle==before.progress.home.angle,"postgame upgrade debit once");
        check(archive::milestone(before.progress,s()),"immediate upgrade write");
        reload("expanded shelter");
    }
    void hazards(){
        opening(true);alarms();bench();
        go(1.97,2.132);go(5.526,2.209);go(6.25,0);exit(Room::Press);
        go(3.24,1.661);trial(Cause::Pressed,X,3.);press();
        trial(Cause::Beam,X,2.);grid();
        trial(Cause::Draft,X,2.);turbine();
        flood(true);trial(Cause::Floor,X,2.);current();
        trial(Cause::Heat,X,2.);burner();
        go(1.51,.09);use(K::Brake);trial(Cause::Shaft,{},12.);lift();file();
        auto saved=w;bool caught=false;
        for(V pos:std::array<V,3>{{{1.,-.016,0},{1.06,-3.01,0},{1.,3.01,0}}}){
            w=saved;
            go(pos.x,pos.y,false,.21);
            for(int i=0;i<180;++i){wait(1./30.);if(s().trouble==Cause::Net){caught=true;break;}}
            if(caught)break;
        }
        check(caught,"net capture");
        wait(1.42);reload("net");collector();street();
        bridge();home();improve();
        auto bad=w.snapshot();++bad.progress.home.stash;
        check(archive::encode(bad,1).empty()&&!w.resume(bad),"reject added inventory");
        bad=w.snapshot();bad.progress.home.at=sleepHere;
        check(archive::encode(bad,1).empty(),"avoid chest on respawn");
        bad=w.snapshot();bad.progress.home.at.x=std::numeric_limits<double>::quiet_NaN();
        check(!w.resume(bad),"reject malformed transform");
    }
};
int main(int argc,char** argv){
    fs::path base=argc>2?fs::path(argv[2]):fs::path("PortableBuild/Cold");
    if(argc>1&&std::string(argv[1])=="load"){
        auto read=[&](const char* name){
            std::ifstream f(base/name,std::ios::binary);
            return archive::Bytes(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());
        };
        archive::Journal disk;
        Snapshot current;
        if(!disk.read(read("A.bte"),read("B.bte"),current)||disk.sequence!=42)return 2;
        World fresh;
        if(!fresh.resume(current))return 3;
        const auto& h=fresh.state().p.home;
        if(!(h.owned&&h.chest&&h.stash==1&&h.timber==1&&h.rested&&h.harvest==63&&h.used==10&&
           h.expanded&&h.roofed&&h.lantern&&
           distance(fresh.state().pos,sleepHere)<.01))return 4;
        if(read("B.bte")!=archive::encode(fresh.snapshot(),42))return 5;
        std::cout<<"cold process loaded sequence 42, verified extended plot, roof, exact inventory, transform, respawn and journal bytes\n";
        return 0;
    }
    Safety r;r.hazards();
    if(!fs::create_directory(base))return 6;
    for(int i=0;i<=1;++i){
        auto data=archive::encode(r.w.snapshot(),41+i);
        std::ofstream output(base/(i?"B.bte":"A.bte"),std::ios::binary);
        output.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
        if(!output.good())return 7;
    }
    std::cout<<"recovery checks="<<r.checks<<"\n";
}
