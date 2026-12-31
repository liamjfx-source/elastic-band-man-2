#pragma once
#include "Player.h"
#include "Core/BTEScreen.h"
#include "Core/BTEEncounters.h"
namespace run {
// A player operating only the front of the game. No named interactions,
// camera setters, aim solutions, progress or movement state reach the model.
struct Pilot:Player{
    using B=Button;using K=Kind;
    Director d;
    Device device=Device::Xbox;
    double hz=30.;
    Input controls{};
    int ticks=0,cycled=0,interactions=0,hitTests=0;
    ui::Glass tablet;
    ui::Layout surface;
    bool tapToHold=false;
    bool reduced=false,sideBench=false,listen=false;
    int row=-1;
    std::function<void(Pilot&)> observer;
    void buttonAt(Input& in,B k,int finger){
        auto& current=tablet.fingers[finger];
        if(current.mode==3&&current.button==k){
            tablet.feed(surface,in,finger,true,current.last*surface.units,true);
            return;
        }
        for(auto it=surface.buttons.rbegin();it!=surface.buttons.rend();++it)if(it->button==k&&(row<0||it->choice==row)){
            tablet.feed(surface,in,finger,true,it->box.centre()*surface.units,true);
            check((in.held&bit(k))!=0,"touch bound to intended action");++hitTests;return;
        }
        check(false,std::string("touch button absent: ")+Director::glyph(device,k)+" prompt="+d.prompt.action);
    }
    Input touch(Input requested){
        Input in;tablet.chosen=-1;
        surface.render(w,d,{});
        // Two fingers can draw and line up simultaneously. Taps must hit
        // the same rendered rectangle as a real pointer.
        int i=0;
        for(B key:{B::Pull,B::Aim,B::Interact,B::Grip,B::Loop,B::Next,B::Jump,B::Confirm,
                   B::Skip,B::Back,B::Center,B::Menu,B::Up,B::Down}){
            if(!(requested.held&bit(key)))continue;
            buttonAt(in,key,i++);
        }
        for(;i<3;++i)tablet.feed(surface,in,i,false,{},true);
        const auto& m=requested.move;
        ui::Point stick{m.y,-m.x};
        tablet.feed(surface,in,3,m.len()>.01,(surface.stick()+stick*(requested.run?76.:48.))*surface.units,true);
        if(requested.yaw||requested.pitch){
            ui::Point start{surface.width*.58,274.};
            tablet.feed(surface,in,4,true,start*surface.units,true);
            auto to=start+ui::Point{requested.yaw/.0058,-requested.pitch/.0051};
            check(to.x>0&&to.x<surface.width&&to.y>0&&to.y<surface.height,"screen swipe");
            tablet.feed(surface,in,4,true,to*surface.units,true);
        }
        tablet.feed(surface,in,4,false,{},true);
        if(tablet.chosen>=0)d.menu.cursor=tablet.chosen;
        return in;
    }
    void frame(Input in={}){
        if(device==Device::Touch)in=touch(in);
        in.device=device;controls=in;d.drive(w,in,1./hz);++ticks;time=ticks/hz;
        check(s().pos.finite()&&d.lens.eye.finite()&&distance(d.lens.eye,d.lens.look)>.01,"visible camera");
        check(!s().recover,"unexpected checkpoint reset");
        events+=int(w.events().size());
        if(observer)observer(*this);
        w.clearEvents();
    }
    void frames(double t,Input in={}){
        for(int i=0;i<std::max(0,int(std::round(t*hz)));++i)frame(in);
    }
    void tap(B key,double after=.14){
        Input in;in.hold(key);frame(in);frames(after);
    }
    void walk(V v,bool run=false){
        Input in;in.move=v.flat().spun(-d.yaw);in.run=run;
        if(device==Device::Keys){
            // A keyboard supplies full axes only. Drop a component when it
            // would drive wide of the nearer target.
            auto key=[](double n){return n>.194?1.:n<-.194?-1.:0.;};
            in.move={key(in.move.x),key(in.move.y),0.};
        }
        frame(in);
    }
    void go(double x,double y,bool run=false){
        V target{x,y,0};auto room=s().room();
        for(int i=0;room==s().room()&&horizontal(target,s().pos)>.081&&i<13*hz;++i){
            auto delta=(target-s().pos).flat();
            walk(delta.unit()*clamp(delta.len()/.172),run&&delta.len()>.42);
        }
        check(room!=s().room()||horizontal(target,s().pos)<.096,"walk "+std::to_string(x)+","+std::to_string(y));
        frames(.09);
    }
    void pick(Key k,double gap=.14){
        for(int tries=0;tries<15&&(d.prompt.target!=k||!d.prompt.focusable);++tries){
            ++cycled;tap(B::Next,.032);
        }
        auto& line=d.prompt;
        check(line.target==k&&line.focusable,"wanted "+std::to_string(index(k.kind))+" item "+std::to_string(k.item)+" got "+line.action);
        check(line.button==B::Grip||line.button==B::Interact,"show action before pressing it for "+line.action);
        ++interactions;tap(line.button,gap);
    }
    void tie(Rig r,bool reverse=false){
        tap(B::Loop);
        pick({reverse?K::Second:K::First,r});
        if(r==Rig::Blower)pick({K::Guide,r});
        Key end{reverse?K::First:K::Second,r};
        pick(end,.56);check(!tied(s().p,r),"must secure the turn");
        pick(end);check(tied(s().p,r),"tie both ends");
    }
    void draw(Rig r){
        pick({K::Sling,r});
        check(s().hand.mode==Work::Loaded,"ball in the sling");
        Input press;press.hold(B::Pull);
        if(!tapToHold)frames(1.28,press);
        else {tap(B::Pull,1.28);press={};}
        check(s().hand.mode==Work::Drawing,"holding the trigger");
        if(r!=Rig::Giant){
            press.hold(B::Aim);frame(press);
            check(d.arc.allowed,"stroke reaches target");
        }
        if(tapToHold){frame();tap(B::Pull,.0);}else frame();
    }
    bool practice=false;
    void training(){
        go(5.33,-3.06);pick(K::Training,2.66);
        check(s().room()==Room::Training,"at the underground studio");
        auto drill=[&](Lesson x,double t=.24){pick({K::Drill,index(x)},t);};
        drill(Lesson::Reach);
        go(3.36,0.);
        Input jump;jump.hold(B::Jump);jump.move=X;
        frames(.51,jump);jump.held=0;frames(.02,jump);frames(.95);
        check(s().pos.z>.39,"yellow low block");
        Input stretch;stretch.hold(B::Pull);frames(.32,stretch);
        check(d.stretching&&d.arc.allowed,"foam pad");
        if(tapToHold){frame();tap(B::Pull,.0);}
        frames(2.34);pick(K::Hook,1.85);
        go(19.67,.17);drill(Lesson::Rebound,1.63);drill(Lesson::Roll,.92);
        go(14.,6.35);go(20.42,6.38);go(20.43,4.35);drill(Lesson::Squeeze,1.32);
        go(23.,-6.18);go(5.61,-6.18);drill(Lesson::Capacity);
        go(8.14,-6.16);drill(Lesson::Wood);go(10.67,-6.17);drill(Lesson::Scrap);
        go(13.16,-6.22);drill(Lesson::Make);go(15.68,-6.31);drill(Lesson::Fit);
        go(2.,-6.1);go(2.08,-4.09);pick(K::Test,1.1);tie(Rig::Cushion);
        pick(K::Test,1.14);
        go(2.69,-3.88);go(2.69,.45);go(2.11,6.37);tie(Rig::Practice,true);
        draw(Rig::Practice);frames(1.42);
        check(s().p.lessons==lessonMask,"all fourteen stations");
        go(.085,5.54);go(.085,0);
        pick(K::Training,2.81);
        check(s().room()==Room::Chamber&&s().p.free&&!s().p.ammo&&!s().p.spare,"ride back with only practice stamps");
        go(5.28,.13);
    }
    void boot(bool skip){
        surface.size(2048,1536);
        d.device=device;d.reset(w);frames(.196);
        if(skip)tap(B::Skip);else frames(45.);
        check(s().active()&&s().p.clamp,"start in the clamp");
        if(tapToHold||reduced){
            tap(B::Menu);auto rows=d.menu.rows(s());
            for(auto option:{Choice::Toggle,Choice::Motion}){
                if((option==Choice::Toggle&&!tapToHold)||(option==Choice::Motion&&!reduced))continue;
                for(size_t i=0;rows.at(d.menu.cursor)!=option&&i<rows.size();++i)tap(B::Down,.061);
                row=d.menu.cursor;tap(B::Confirm);row=-1;
            }
            tap(B::Back);
            check(!s().paused&&w.options.toggle==tapToHold&&w.options.lowerMotion==reduced,"pause panel accessibility");
        }
        pick(K::Vice);pick(K::Spool);tie(Rig::Cuff);pick(K::Release,1.21);
        go(.04,-2.4);go(3.94,-2.4);go(4.04,0.);
        if(practice)training();
        for(int i=0;i<4*hz&&!s().leaving();++i)walk(X,true);
        check(s().leaving(),"practice optional");frames(.16);tap(B::Confirm);
        for(int i=0;i<3*hz&&s().room()==Room::Chamber;++i)walk(X,true);
        check(s().room()==Room::Workshop,"workshop entered");
        go(2.12,0.);pick(K::Drawer,.65);pick(K::Balls);
        if(sideBench){
            pick(K::Bin);pick(K::Tap,.67);pick(K::Balls);pick(K::Drawer,.55);
            pick(K::Cabinet,.51);pick(K::Fuse);pick(K::Cabinet,.51);
            go(2.53,-1.496);pick(K::Fold,1.02);go(2.49,-2.493);pick(K::Trolley,1.65);
            go(4.087,-2.551,true);
            check(s().p.jig&&s().p.cart&&s().p.fuse,"flexible bench positions");
        }
        tie(Rig::Bench);draw(Rig::Bench);
        frames(1.55);check(s().down(Camera::Door)&&w.open(),"workshop rescue camera out");
    }
    void exit(Room room){
        check(w.open(),"door released");frames(.78);go(14.25,0,true);
        check(s().room()==room,std::string("arrived ")+names[index(room)]);
    }
    void rooms(){
        go(1.97,2.132);go(5.526,2.209);go(6.25,0);exit(Room::Press);
        if(s().p.spare<capacity){go(.934,-2.04);pick(K::Spool);go(1.05,0);}
        go(2.377,-1.823);tie(Rig::West);
        go(4.28,-1.1);go(4.28,1.33);go(3.881,1.33);tie(Rig::East,true);pick(K::Trolley,2.181);
        check(s().mech(Rig::West).stops&&s().mech(Rig::East).stops,"trolley safe, two catches");
        go(2.,1.34);go(10.63,1.29);pick({K::Catch,Rig::West});exit(Room::Laser);
        go(1.9,-1.24);tie(Rig::Laser);go(2.,.52);pick(K::Switch,1.);
        go(3.93,-1.71);go(10.87,-1.71);exit(Room::Fan);
        go(2.376,1.322);tie(Rig::Blower);go(5.66,0);pick(K::Hook,1.88);exit(Room::Flood);
        go(.69,1.683);pick(K::Photograph);tie(Rig::Inlet);
        go(.414,-1.451);pick(K::Trolley,1.78);go(2.254,0);pick(K::Lock);
        tie(Rig::Truck);draw(Rig::Truck);frames(1.34);
        check(s().down(Camera::Coolant),"second independent camera");
        go(2.67,1.123);go(2.821,2.81);go(10.416,2.72);pick(K::Hatch,1.);
        go(11.86,.22);exit(Room::Current);
        go(.84,-.59);tie(Rig::Platform);go(2.94,0);pick(K::Hook,1.8);pick({K::Hook,1},1.8);exit(Room::Furnace);
        go(1.,-1.097);tie(Rig::Belt);go(2.855,1.811);tie(Rig::Burner,true);
        go(5.,-2.13);go(9.478,-2.161);pick(K::BeltDoor);go(13.04,-1.18);go(13.11,.02);
        exit(Room::Lift);
        go(1.632,.14);pick(K::Brake,.18);pick(K::Hook,1.75);
        check(s().pos.z>2.5,"caught emergency beam");tie(Rig::Catch);pick({K::Hook,1},1.82);exit(Room::Archive);
        go(3.49,-2.27);pick(K::Slide);if(listen)frames(tapeLength);
        go(5.743,-.328);
        pick(K::Photograph);pick(K::Prototype);pick(K::File);
        go(5.841,2.066);go(9.124,2.296);exit(Room::Collector);
    }
    void until(Boss::Phase phase,double t=0.){
        auto& b=s().p.boss;
        for(int i=0;i<9*hz&&(b.phase!=phase||b.clock<t);++i)frame();
        check(b.phase==phase&&b.clock>=t,"wait for attack "+std::to_string(phase));
    }
    void robot(){
        for(int side=0;side<2;++side){
            auto socket=playerSocket(side);double sign=side?1.:-1.;
            if(!side){go(.52,sign*2.68,true);go(3.37,sign*2.68,true);}
            else{go(7.85,-3.17,true);go(7.95,3.19,true);}
            go(socket.x,socket.y,true);until(Boss::NetAim,1.32);
            go(socket.x,sign*1.73,true);until(Boss::Reach);
            go(socket.x,socket.y,true);until(Boss::Reach,clawFollow+.053);
            go(socket.x,sign*1.86,true);until(Boss::Snag);
            go(socket.x,socket.y,true);
            tie(side?Rig::ClawR:Rig::ClawL,!side);
            until(Boss::Exposed);pick(K::Cable);
            check(s().p.boss.stage==side+1,"unplug vulnerable wrist");
        }
        go(7.224,0);tie(Rig::Giant);draw(Rig::Giant);frames(1.41);
        check(s().pos.z>10&&s().pose.motion==Motion::Giant,"cleared skylight");
        frames(1.3);check(s().room()==Room::Pursuit,"on roof");
    }
    void street(){
        go(.97,-5.41,true);frames(1.51);
        check(s().pos.z<-9.87,"fall to lower road");
        go(15.43,-5.48,true);go(15.41,-4.15);go(18.45,-4.15,true);go(18.41,-5.94);
        pick(K::Shutter);
        check(s().p.cover&&openingHeight(s().clock)<winding&&openingHeight(s().clock)>1.69,"rolling down");
        World cold;check(cold.resume(w.snapshot())&&distance(cold.state().pos,belowShop)<.01&&
            openingHeight(cold.state().clock)<.001,"reload inside shutter, no return to roof");
        check(cold.get(K::Shutter)&&cold.reachable(*cold.get(K::Shutter)),"still reach the ratchet");
        frames(2.);
        check(s().p.cover&&s().clock.attention==0.,"hide behind shop counter");
        pick(K::Shelter);pick(K::Shutter);
        go(18.41,-4.14);go(21.63,-4.124);go(22.031,-5.349);
        go(43.01,-5.611,true);go(43.99,-2.112,true);
        check(s().room()==Room::Bridge,"rejoin bridge from road");
    }
    void roofs(){
        go(5.52,0);pick(K::Hook,1.97);
        go(15.04,0);
        for(int i=0;i<int(std::round(hz*.98));++i)walk(X);
        frames(.35);check(s().pose.motion==Motion::Bounce,"bounce on awning");
        frames(1.);pick(K::Ladder,1.44);
        check(s().pos.z>-1.4&&s().pos.x>22.3,"climb by gutter");
        go(26.77,0);
        Input aim;aim.hold(B::Pull);frames(.24,aim);
        V end{32.62,0,-2.43};
        if(tapToHold)aim={};
        for(int i=0;i<8;++i){
            aim.yaw=clamp(std::remainder(bearing(end-s().pos)-d.yaw,2*pi),-.64,.64);
            aim.pitch=(horizontal(end,s().pos)-d.range)/9.1;
            frame(aim);
        }
        check(d.stretching&&d.arc.allowed&&distance(d.arc.first.centre,end)<.05,"roof landing preview");
        if(tapToHold)tap(B::Pull,.0);
        frames(2.3);check(horizontal(s().pos,end)<.09,"roof marker accurate on release");
        go(37.42,0);go(44.26,.04);
        check(s().room()==Room::Bridge,"bridge from rooftops");
    }
    void freedom(){
        go(.741,1.87);
        if(!s().p.spare)pick(K::Spool);
        if(!s().p.ammo){pick(K::Drawer,.61);pick(K::Balls);}
        go(1.419,0);tie(Rig::Rail,true);draw(Rig::Rail);frames(1.61);
        check(s().down(Camera::Tracker),"last lens");
        go(4.055,.09);pick(K::Hook,1.85);pick({K::Hook,1},1.88);
        check(s().p.joined,"crowd welcomes player");
        go(16.946,.313);pick(K::Arthur,1.11);pick(K::Response,2.57);
        check(s().p.waved&&!s().p.offer,"wave before offer");
        frames(15.81);pick(K::Accept);
        go(23.9,1.06);pick(K::Boat,.21);check(s().room()==Room::Crossing,"on fishing boat");
        frames(voyage+.11);check(s().room()==Room::Island,"first land");
    }
    void settle(){
        go(11.92,0.);pick(K::Deed);go(10.91,2.184);pick({K::Branch,1});
        go(8.95,1.77);pick({K::Branch,0});go(14.025,3.186);
        pick(K::Tools);pick(K::Light);pick(K::Plan);pick(K::Build);
        check(s().p.home.packed&&s().p.home.timber==1,"craft once");
        go(14.12,.62);go(15.13,.62);tap(B::Loop);
        check(w.canPlace(),"preview on flat meadow");pick(K::Place);
        pick(K::Stow);go(14.663,-2.092);go(16.437,-2.131);pick(K::Bed);
        check(s().resting(),"settle on the sleeping bag");frames(sleepTime+.61);
        auto& home=s().p.home;
        check(home.owned&&home.chest&&home.stored&&home.rested&&home.stash==1&&home.timber==0,"first night");
        auto disk=archive::encode(w.snapshot(),14);World fresh;Snapshot saved;uint64_t seq=0;
        check(archive::decode(disk,saved,seq)&&fresh.resume(saved)&&seq==14,"separate new instance");
        check(archive::encode(fresh.snapshot(),seq)==disk&&distance(fresh.state().pos,sleepHere)<.001,"reload at camp");
    }
    void improve(){
        go(14.1,-2.13);go(12.08,-2.871);pick({K::Branch,2});
        go(13.71,-5.951);pick({K::Branch,4});
        go(12.91,-1.866);pick(K::Expand);
        go(13.68,5.783);pick({K::Branch,3});go(17.821,5.812);pick({K::Branch,5});
        go(13.88,5.756);go(14.19,3.865);pick(K::Blueprint);
        check(s().awningPreview,"optional lean-to preview");tap(B::Back);
        check(!s().awningPreview&&s().p.home.timber==5,"preview refund");
        pick(K::Blueprint);pick(K::Plank);
        auto& h=s().p.home;
        check(h.roofed&&h.timber==1&&h.stash==1&&h.used==10,"optional lean-to materials");
    }
    void complete(bool skip,bool road){
        boot(skip);rooms();robot();if(road)street();else roofs();freedom();settle();
    }
};
}
