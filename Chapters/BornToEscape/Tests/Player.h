#pragma once
#include "Core/BTEArchive.h"
#include "Core/BTEDirector.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <functional>
#include <stdexcept>
namespace run {
using namespace bte;
struct Player {
    World w;
    int checks=0;
    int events=0;
    double time=0.;
    bool continuous=false;
    std::function<void(Player&)> capture;
    const Play& s()const{return w.state();}
    void check(bool condition,const std::string& why){
        ++checks;
        if(condition)return;
        auto p=s().pos;
        std::cerr<<"FAILED at "<<time<<"s "<<names[index(s().room())]<<" "<<p.x<<","<<p.y<<","<<p.z
                 <<" state="<<index(s().hand.mode)<<" msg="<<s().message<<" goal="<<w.hint().objective
                 <<"\n  "<<why<<"\n";
        throw std::runtime_error(why);
    }
    void wait(double seconds,Control input={}){
        int frames=int(std::round(seconds/tick));
        for(int i=0;i<frames;){
            int n=std::min(4,frames-i);
            w.advance(n*tick,input);i+=n;time+=n*tick;
            events+=int(w.events().size());
            if(capture)capture(*this);
            w.clearEvents();
        }
    }
    void go(double x,double y,bool run=false,double tolerance=.084){
        auto room=s().room();
        V dest{x,y,0};
        int n=0;
        while(horizontal(s().pos,dest)>tolerance&&s().room()==room&&n++<400){
            V heading=(dest-s().pos).flat();
            double scale=std::min(1.,heading.len()/.19);
            wait(4*tick,{heading.unit()*scale,run});
        }
        check(n<400,"path to "+std::to_string(x)+","+std::to_string(y));
        wait(.05);
    }
    int switches=0,directed=0,maxSwitches=0;
    bool cycleAudit=false;
    void cycleProof(Key k){
        World model=w;
        Director pad;pad.reset(model);Input keys;keys.device=Device::Xbox;
        // The player sees a highlighted label, then presses Y. We may only
        // use the user-facing Next button to reach an optional prop.
        int count=0;
        keys.press(Button::Next);
        for(;count<=int(model.nodes().size())&&pad.prompt.target!=k;++count)
            pad.drive(model,keys,0.);
        check(pad.prompt.target==k&&pad.prompt.focusable,"accessible focus "+std::to_string(index(k.kind)));
        switches+=count;++directed;maxSwitches=std::max(maxSwitches,count);
        keys.pressed=0;keys.press(Button::Interact);
        pad.drive(model,keys,0.);
        World direct=w;
        check(direct.use(k),"reachable test action");
        const auto& a=model.state();const auto& b=direct.state();
        check(archive::encode(model.snapshot(),7)==archive::encode(direct.snapshot(),7)
              &&a.pose.motion==b.pose.motion&&a.hand.mode==b.hand.mode&&a.hand.rig==b.hand.rig
              &&a.hand.reverse==b.hand.reverse&&a.hand.guided==b.hand.guided&&a.message==b.message
              &&a.lesson.direction==b.lesson.direction&&model.events().size()==direct.events().size(),
              "highlighted action differs from the interaction");
    }
    void use(Key k,double dt=.14){
        if(cycleAudit)cycleProof(k);
        check(w.use(k),"use "+std::to_string(index(k.kind))+" ("+std::to_string(k.item)+")");
        wait(dt);
    }
    void key(Action::Type cmd,double dt=.08){check(w.act({cmd}),"action "+std::to_string(index(cmd)));wait(dt);}
    void knot(Rig r,bool reverse=false,bool guide=false){
        key(Action::Select);
        use({reverse?Kind::Second:Kind::First,r});
        if(guide)use({Kind::Guide,r});
        Key finish{reverse?Kind::First:Kind::Second,r};
        auto n=s().p.spare;
        use(finish,.51);
        check(s().p.spare==n&&!tied(s().p,r),"only securing should consume a loop");
        use(finish);
        check(tied(s().p,r)&&s().p.spare==n-1,"loop ledger");
    }
    void reload(const std::string& label){
        auto snap=w.snapshot();auto bytes=archive::encode(snap,13);
        check(!bytes.empty(),"encode "+label);
        Snapshot read;uint64_t seq=0;
        check(archive::decode(bytes,read,seq)&&seq==13,"decode "+label);
        World fresh;check(fresh.resume(read),"cold resume "+label);
        check(bytes==archive::encode(fresh.snapshot(),13),"stable checkpoint "+label);
        if(!continuous)w=std::move(fresh);
    }
    void opening(bool skip){
        if(skip)key(Action::Skip,0);
        else {wait(44.91);check(s().intro()&&!w.use(Kind::Vice),"no premature interaction");wait(11*tick);}
        check(!s().intro()&&s().active()&&s().room()==Room::Chamber&&!s().p.free,"initial playable state");
        check(!w.act({Action::Select}),"zero supply");
        check(!w.use(Kind::Spool),"locked clamp");
        use(Kind::ToggleLamp);use(Kind::ToggleLamp);use(Kind::TurnReel);use(Kind::Notes);
        use(Kind::Vice);use(Kind::Spool);
        check(s().p.spare==1,"first reach");
        use(Kind::Release,.42);
        check(s().trouble==Cause::Caught&&s().mech(Rig::Cuff).fires==1,"free lever fires");
        wait(1.25);
        check(s().active()&&s().p.spare==1&&!s().p.free,"failed release recovery");
        key(Action::Select);use({Kind::First,Rig::Cuff});key(Action::Cancel);
        check(s().p.spare==1,"cancel first end");
        knot(Rig::Cuff,true);
        use({Kind::Second,Rig::Cuff});check(s().p.spare==1,"safe untying");
        knot(Rig::Cuff);
        reload("restrained cuff");
        use(Kind::Release,.41);
        check(s().p.free&&s().mech(Rig::Cuff).travel<firingLine(Rig::Cuff),"held cuff");
        check(!w.use({Kind::First,Rig::Cuff}),"refuse loaded untying");
        wait(.58);use(Kind::Release,1.);
        check(s().mech(Rig::Cuff).stops==2&&s().mech(Rig::Cuff).fires==1,"repeated restraint");
        go(.1,2.49);go(3.62,2.49);
        use({Kind::Catch,Rig::Cuff});use({Kind::Second,Rig::Cuff});
        check(s().p.spare==1&&!tied(s().p,Rig::Cuff),"far-side interlock");
        go(4,0);
        for(int i=0;i<120&&!s().leaving();++i)wait(.033,{X,true});
        check(s().leaving(),"choice before practice ends");
        auto foot=s().pos;
        wait(.43,{X,true});
        check(distance(s().pos,foot)==0.&&!w.act({Action::Jump}),"no walking through choice");
        key(Action::Continue,.02);go(14.25,0,true);
        check(s().room()==Room::Workshop,"first doorway");
    }
    void bench(){
        check(!w.use(Kind::Drawer),"out of reach drawer");
        go(2.08,0);use(Kind::Drawer,.52);use(Kind::Balls);
        check(!w.use(Kind::Fuse),"closed drawer conceals fuse");
        use(Kind::Cabinet,.52);use(Kind::Fuse);use(Kind::Cabinet,.52);
        use(Kind::Radio);use(Kind::Radio);use(Kind::ToggleLamp);use(Kind::ToggleLamp);
        knot(Rig::Bench,true);use({Kind::Sling,Rig::Bench});
        key(Action::Draw,.32);auto weak=w.preview();
        wait(.95);auto strong=w.preview();
        check(strong.v.len()>weak.v.len()*1.5,"variable power");
        key(Action::Cancel);check(s().p.ammo==ammoMax,"relax without shot");
        use({Kind::Sling,Rig::Bench});key(Action::Draw,.6);w.aimBy(.62,-.31);
        auto miss=w.preview();
        check(!miss.allowed&&miss.first.hit,"miss hits scenery");
        key(Action::Loose,3.9);
        check(!s().down(Camera::Door)&&!s().balls.empty(),"missing doesn't cut the camera");
        check(s().balls.front().resting,"miss bounces and settles");
        V at=s().balls.front().p;
        // The nearest accessible recovery point must be behind real cover.
        if(at.x>4.9){
            go(2.1,2.4);go(4.95,2.4);
            go(at.x,at.y,true,.18);
        }else go(at.x,at.y,true,.18);
        use({Kind::Pickup,0});
        check(s().p.ammo==ammoMax,"physical ammo recovery");
        if(continuous&&at.x>4.9){
            go(4.95,2.31,true);go(2.19,2.24,true);
        }else key(Action::Restart);
        go(2.06,0);
        use({Kind::Sling,Rig::Bench});key(Action::Draw,1.22);key(Action::Assist);
        auto curve=w.preview();
        check(curve.allowed&&curve.first.camera==Camera::Door,"aim assist predicts first hit");
        key(Action::Loose,0);wait(curve.time-.03);
        check(!s().down(Camera::Door),"no early hit");wait(.06);
        check(s().down(Camera::Door)&&s().p.eyes[0].spin>1.39&&s().p.eyes[0].alarm==0,
              "physical strike and alarm cut");
        check(!s().down(Camera::Coolant)&&!s().down(Camera::Tracker)&&!w.scan().active,"independent cameras");
        reload("workshop");
        check(s().down(Camera::Door)&&w.open()&&!w.scan().active,"disabled state persists");
    }
    void testJournal(){
        using namespace archive;
        auto oldData=encode(w.snapshot(),1),nextData=encode(w.snapshot(),2);
        Journal j;Snapshot snap;
        check(j.commit(oldData,oldData)&&j.slot==0,"journal first write");
        for(size_t i=0;i<nextData.size();++i){
            auto damaged=nextData;damaged[i]^=0x80u;
            check(!j.commit(nextData,damaged)&&j.slot==0,"write readback mismatch");
            check(j.read(oldData,damaged,snap)&&j.slot==0,"invalid byte");
            damaged.resize(i);
            check(j.read(oldData,damaged,snap)&&j.slot==0,"torn write");
        }
        check(j.commit(nextData,nextData)&&j.slot==1&&j.sequence==2,"journal rotation");
        check(j.read(oldData,nextData,snap)&&j.slot==1,"newest good generation");
        check(!j.read({1,2},{3,4},snap),"bad pair held");
    }
};
}
