#pragma once
#include "Player.h"
#include "Core/BTEEncounters.h"
namespace run {
struct Route:Player {
    using K=Kind;
    void checkpoint(Room room){
        check(s().room()==room,std::string("arrive ")+names[index(room)]);
        std::cout<<names[index(room)]<<" @"<<time<<"\n"<<std::flush;
        reload(names[index(room)]);
    }
    void exit(Room next){
        check(w.open(),"exit unlocked");wait(.78);go(14.25,0,true);checkpoint(next);
    }
    void refill(){
        if(s().p.spare>=capacity)return;
        go(.934,-2.04);use(K::Spool);go(1.05,0);
    }
    void escape(bool skip){
        opening(skip);bench();go(1.97,2.132);go(5.526,2.209);go(6.25,0);exit(Room::Press);
    }
    void press(){
        refill();go(2.377,-1.823);knot(Rig::West);
        use(K::Trolley,2.16);
        check(s().mech(Rig::West).stops==1&&s().mech(Rig::East).fires==1,"partial restraint");
        check(!w.use({K::First,Rig::West}),"load lock");
        go(3.696,-1.55);use(K::Trolley,1.81);
        go(3.764,-1.1);go(3.881,1.33);knot(Rig::East,true);
        use(K::Trolley,2.181);
        check(s().mech(Rig::West).stops==2&&s().mech(Rig::East).stops==1,"two latches");
        reload("secured test plate");
        check(s().mech(Rig::East).held&&s().mech(Rig::West).held,"held weight persisted");
        go(2.,1.34);go(10.63,1.29);use({K::Catch,Rig::West});exit(Room::Laser);
    }
    void grid(){
        go(1.9,-1.24);knot(Rig::Laser);go(2.,.52);use(K::Switch,1.);
        go(3.93,-1.71);go(10.87,-1.71);exit(Room::Fan);
    }
    void turbine(){
        go(1.89,.62);use(K::Switch,1.);
        go(2.376,1.322);key(Action::Select);use({K::First,Rig::Blower});
        check(!w.use({K::Second,Rig::Blower}),"straight fan tie rejected");
        key(Action::Cancel);knot(Rig::Blower,false,true);go(5.66,0);
        use(K::Hook,1.88);check(s().pos.x>10.54,"fan swing");exit(Room::Flood);
    }
    void flood(bool recovery){
        go(.69,1.683);use(K::Photograph);if(!recovery)knot(Rig::Inlet);
        go(.414,-1.451);use(K::Trolley,1.78);
        go(2.254,0);use(K::Lock);
        knot(Rig::Truck);check(!w.use(K::Lock),"don't move under load");
        use({K::Sling,Rig::Truck});key(Action::Draw,.72);w.aimBy(0,-.281);
        auto blocked=w.preview();check(blocked.first.hit&&blocked.first.type==Mount::Partition,"blocked by divider");
        key(Action::Loose,2.);check(!s().down(Camera::Coolant),"no through-wall hit");
        use({K::Sling,Rig::Truck});key(Action::Draw,1.26);key(Action::Assist);
        check(w.preview().allowed,"clear over divider");key(Action::Loose,1.16);
        go(2.329,2.75);go(10.416,2.72);use(K::Hatch,1.);
        if(recovery){
            check(s().clock.flood&&s().clock.water>.2,"rising coolant");
            wait(1.51);go(9.34,2.64);
            use({K::Crate,3},.93);use({K::Crate,2},.94);
            use(K::Drain,2.01);check(!s().clock.flood&&s().p.drained,"drain response");
            go(6.32,2.87);go(2.68,2.931);go(2.6,1.47);go(.69,1.685);knot(Rig::Inlet,true);
            go(2.42,1.37);go(2.81,2.824);
            go(10.673,2.824);use(K::Hatch,1.);
        }
        go(11.86,.22);exit(Room::Current);
    }
    void current(){
        go(.84,-.59);knot(Rig::Platform);go(2.94,0);
        use(K::Hook,1.8);check(s().clock.hop==1,"centre platform");
        use({K::Hook,1},1.8);exit(Room::Furnace);
    }
    void burner(){
        go(1.,-1.097);knot(Rig::Belt);go(2.855,1.811);knot(Rig::Burner,true);
        go(5.,-2.13);go(9.478,-2.161);use(K::BeltDoor);go(13.04,-1.18);go(13.11,.02);
        exit(Room::Lift);
    }
    void lift(){
        go(1.632,.14);use(K::Brake,.18);use(K::Hook,1.75);
        check(s().pos.z>2.5,"caught lift beam");
        knot(Rig::Catch);use({K::Hook,1},1.82);exit(Room::Archive);
    }
    void file(){
        go(3.49,-2.27);use(K::Slide);go(5.743,-.328);
        use(K::Photograph);use(K::Prototype);use(K::File);
        check(s().p.archive&&s().p.record&&s().p.prototype,"archive discoveries");
        go(5.841,2.066);go(9.124,2.296);exit(Room::Collector);
    }
    void lab(bool skip,bool rescue){
        escape(skip);press();grid();turbine();flood(rescue);current();burner();lift();file();
    }
};
}
