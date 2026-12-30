#pragma once
#include "RunRoute.h"
namespace run {
struct EndToEnd:Route{
    void phase(Boss::Phase ph,double t=0.,double limit=10.){
        double end=time+limit;
        while(time<end&&(s().p.boss.phase!=ph||s().p.boss.clock<t))wait(1./30.);
        check(s().p.boss.phase==ph,"robot phase "+std::to_string(ph));
    }
    void collector(){
        for(int side=0;side<2;++side){
            V socket=playerSocket(side);double sign=side?1.:-1.;
            if(continuous&&side==1){go(7.85,-3.17,true);go(7.95,3.19,true);}
            else {go(.52,sign*2.68,true);go(3.37,sign*2.68,true);}
            go(socket.x,socket.y,true);
            phase(Boss::NetAim,1.46);
            go(socket.x,sign*1.73,true);
            phase(Boss::Reach);
            go(socket.x,socket.y,true);
            phase(Boss::Snag);
            knot(side?Rig::ClawR:Rig::ClawL,side==0);
            phase(Boss::Exposed);
            check(s().mech(side?Rig::ClawR:Rig::ClawL).stops>=1,"restrained grab");
            use(K::Cable);
            check(s().p.boss.stage==side+1,"one plug each");
            reload("Collector plug");
        }
        check(s().p.boss.phase==Boss::Down,"defeated robot retained");
        go(7.224,0);knot(Rig::Giant);use({K::Sling,Rig::Giant});key(Action::Draw,.28);
        check(!w.act({Action::Loose})&&s().pose.motion==Motion::Ground,"avoid weak skylight shot");
        key(Action::Draw,1.15);key(Action::Loose,0.);
        auto start=s().pos+origin(s().room());wait(1.41);
        check(s().pos.z>10&&s().pose.motion==Motion::Giant,"real lift through roof");
        wait(1.3);check(distance(s().pos+origin(s().room()),start)>12.,"arrival in same world space");
        checkpoint(Room::Pursuit);
    }
    void street(){
        go(.97,-5.41,true);wait(1.51);
        check(s().pos.z<-9.87&&s().recover==0.,"missed roof recovered on foot");
        go(15.43,-5.48,true);go(15.41,-3.771);go(18.45,-3.44,true);go(18.41,-5.94);
        use(K::Shutter);check(s().p.cover&&streetShelter(s().pos),"hiding spot");
        wait(2.);check(s().clock.attention==0.,"broke drone sight");
        use(K::Shelter);use(K::Shutter);
        go(18.41,-3.56);go(21.63,-3.61);go(22.031,-5.349);
        go(43.01,-5.611,true);go(43.99,-2.112,true);
        checkpoint(Room::Bridge);
    }
    void skyline(){
        go(5.52,0);use(K::Hook,1.97);
        check(s().pos.x>11.6,"crane swing");
        go(15.04,0);wait(.98,{X});wait(.35);
        check(s().pose.motion==Motion::Bounce,"striped awning did the work");
        wait(1.);
        check(s().pos.x>20.,"bounce forward");
        use(K::Ladder,1.44);
        check(s().pos.z>-1.4&&s().pos.x>22.3,"gutter reach");
        go(26.77,0);
        check(w.stretchTo({32.62,0,-2.43}),"landing on the opposite roof");
        wait(2.3);go(37.42,0);
        go(44.26,.04);checkpoint(Room::Bridge);
    }
    void bridge(){
        go(.741,1.87);
        if(!s().p.spare)use(K::Spool);
        if(!s().p.ammo){use(K::Drawer,.61);use(K::Balls);}
        go(1.419,0);knot(Rig::Rail,true);
        use({K::Sling,Rig::Rail});key(Action::Draw,1.25);key(Action::Assist);key(Action::Loose,1.61);
        check(s().down(Camera::Tracker),"last lens");
        go(4.055,.09);use(K::Hook,1.85);use({K::Hook,1},1.88);
        check(s().p.joined&&s().clock.hop==2,"crowd received the second landing");
        go(16.946,.313);use(K::Arthur,1.11);
        check(!s().p.waved&&!s().p.offer,"no automatic story choice");
        use(K::Response,2.57);check(s().p.waved,"return the wave");
        go(19.09,-1.35);wait(12.);go(17.055,.022);use(K::Accept);
        go(23.9,1.06);use(K::Boat,.21);check(s().room()==Room::Crossing,"aboard");
        wait(voyage*.5-.21);
        check(s().pose.motion==Motion::Seat&&s().pos.x>60.,"moving passage");
        wait(voyage*.5+.44);checkpoint(Room::Island);
    }
    void home(){
        go(11.92,0.);use(K::Deed);check(!w.use(K::Deed),"one title");
        go(10.91,2.184);use({K::Branch,1});check(!w.use({K::Branch,1}),"no duplicated timber");
        go(8.95,1.77);use({K::Branch,0});
        go(14.025,3.186);use(K::Tools);use(K::Light);use(K::Plan);use(K::Build);
        check(s().p.home.packed&&s().p.home.timber==1,"cost applied");
        key(Action::Cancel);reload("parked kit");
        go(11.59,0);go(14.24,3.384);use(K::Build);
        check(!w.act({Action::Use,K::Place}),"workbench placement refused");
        go(14.12,.62);go(15.13,.62);key(Action::Rotate);
        check(w.canPlace(),"preview on open ground");use(K::Place);
        auto built=s().p.home;check(built.chest&&!built.packed,"placed once");
        use(K::Stow);check(!w.use(K::Stow),"empty stock protected");
        use(K::Move);key(Action::Cancel);
        check(distance(s().p.home.at,built.at)<.001&&s().p.home.stash==1,"cancel move retained contents");
        use(K::Move);go(14.719,.214);go(15.499,.214);key(Action::Rotate);use(K::Place);
        go(14.663,-2.092);go(16.437,-2.131);use(K::Bed);
        check(s().p.home.rested,"sleep");
        auto before=s().p.home;
        for(int i=0;i<2;++i){
            reload("island");
            auto& h=s().p.home;
            check(h.owned&&h.chest&&h.stored&&h.stash==1&&h.timber==0&&h.harvest==3&&
                  h.angle==before.angle&&distance(h.at,before.at)<.001&&distance(s().pos,sleepHere)<.001,
                "cold ownership, inventory, storage, transform and respawn");
        }
        testJournal();
    }
};
}
