#include "Player.h"
#include "Core/BTEDirector.h"
using namespace run;
using B=Button;
struct Session:Player {
    Device device=Device::Xbox;
    Director d{};
    double hz=60;
    void input(Input in={}){
        in.device=device;
        d.drive(w,in,1./hz);time+=1./hz;
        check(d.lens.eye.finite()&&distance(d.lens.look,d.lens.eye)>.001,"camera frame");
        check(s().pos.finite()&&s().room()!=Room::Count,"valid frame");
        w.clearEvents();
    }
    void frames(double t,Input in={}){
        for(int i=0;i<int(std::ceil(t*hz));++i)input(in);
    }
    void tap(B key,double gap=.141){
        Input in;in.hold(key);input(in);frames(gap);
    }
    void walk(double x,double y){
        V target{x,y,0};
        int retry=0;
        while(horizontal(target,s().pos)>.081&&retry++<int(hz*8)){
            V delta=(target-s().pos).flat();
            Input in;in.move=delta.unit()*clamp(delta.len()/.17);input(in);
        }
        check(horizontal(target,s().pos)<.099,"device walk");frames(.093);
    }
    void actOn(Kind k,double gap=.141){
        check(d.prompt.focusable&&d.prompt.target.kind==k,
              std::string("wanted ")+std::to_string(index(k))+" received "+d.prompt.action);
        tap(B::Interact,gap);
    }
    void pressLoop(Rig r){
        check(d.prompt.button==B::Loop,"one clear first instruction");
        tap(B::Loop);
        actOn(Kind::First);actOn(Kind::Second,.56);actOn(Kind::Second);
        check(tied(s().p,r),"knot without selecting key");
    }
    void goFree(bool skip){
        d.reset(w);w.options.lowerMotion=device==Device::Touch;
        frames(.23);
        auto t=s().movie;tap(B::Menu,.5);
        check(d.menu.open&&s().paused&&s().movie==t,"film paused");
        tap(B::Down);tap(B::Confirm);check(d.menu.teach,"buttons panel");
        tap(B::Back);tap(B::Menu);
        if(skip)tap(B::Skip);else frames(45.);
        check(!s().intro()&&distance(initialView.eye,d.lens.eye)<.001,"identical shoulder handoff");
        std::string hand=Director::glyph(device,B::Interact);
        check(d.prompt.tip.objective=="Tap "+hand+" to reach through.","contextual clamp hint matches trigger");
        tap(B::Jump);tap(B::Grip);
        check(s().p.clamp&&!d.prompt.hint.empty()&&d.prompt.hint.find("once")!=std::string::npos,
            "two unsuitable taps produce a one-tap hint");
        actOn(Kind::Vice);
        auto old=d.prompt.target;
        tap(B::Next);check(d.prompt.target!=old,"cycling");
        tap(B::Prev);check(d.prompt.target==old,"reverse cycling");
        actOn(Kind::Spool);pressLoop(Rig::Cuff);
        actOn(Kind::Release,1.21);check(s().p.free,"chamber clear");
        walk(.04,-2.4);walk(3.94,-2.4);walk(4.04,0.);
    }
    void exercise(){
        walk(5.33,-3.06);actOn(Kind::Training,2.61);
        check(s().room()==Room::Training,"optional entry by lift");
        actOn(Kind::Drill);
        walk(3.36,0.);
        Input in;in.hold(B::Jump);in.move=X;
        frames(.51,in);in.held=0;frames(.02,in);frames(.95);
        check(s().pos.z>.39,"low mat");
        Input aimStick;aimStick.hold(B::Pull);
        frames(.26,aimStick);
        check(d.prompt.tip.objective.find(Director::glyph(device,B::Pull))!=std::string::npos,"stretch action named");
        check(d.stretching&&d.arc.allowed&&distance(d.arc.first.centre,practicePad)<.01,"stretch landing marker");
        frames(2.34);check(horizontal(s().pos,practicePad)<.01,"land on pad");
        tap(B::Grip,1.83);
        check((s().p.lessons&15u)==15u,"first four lessons with ordinary input");
        tap(B::Menu);tap(B::Down);tap(B::Confirm,2.73);
        check(s().room()==Room::Chamber&&s().p.free&&s().p.ammo==0,"release from Pause");
        walk(5.28,.13);
    }
    void breakLens(){
        Input movement;movement.move=X;movement.run=true;
        for(int i=0;i<int(4*hz)&&!s().leaving();++i)input(movement);
        check(s().leaving(),"show workshop decision");
        frames(.15,movement);tap(B::Back);
        check(!s().leaving()&&s().room()==Room::Chamber,"stay to practise");
        walk(10.64,0.);
        for(int i=0;i<int(2*hz)&&!s().leaving();++i)input(movement);
        check(s().leaving(),"repeat workshop decision");
        frames(.12);tap(B::Confirm);
        for(int i=0;i<int(4*hz)&&s().room()==Room::Chamber;++i)input(movement);
        check(s().room()==Room::Workshop,"room boundary");
        walk(2.12,0.);
        actOn(Kind::Drawer,.55);actOn(Kind::Balls);
        pressLoop(Rig::Bench);actOn(Kind::Sling);
        check(d.prompt.tip.objective.find(device==Device::Touch?"Pull":Director::glyph(device,B::Pull))!=std::string::npos,"correct draw verb");
        Input trigger;trigger.hold(B::Pull);
        frames(.75,trigger);d.focusLost(w);
        check(s().paused&&s().hand.mode==Work::Free,"focus loss never fires");
        input();tap(B::Menu);frames(.15);check(!s().paused&&s().balls.empty(),"safe release");
        actOn(Kind::Sling);
        if(device==Device::Touch){
            w.options.toggle=true;tap(B::Pull,1.32);
        }else frames(1.31,trigger);
        check(s().hand.mode==Work::Drawing,"charged");
        if(device==Device::Keys){
            // Aim manually from observed impact. Do not call the solver.
            w.options.assist=false;
            Input aimCorrection=trigger;
            aimCorrection.yaw=.157;aimCorrection.pitch=-.084;input(aimCorrection);
            check(d.arc.allowed,"manual camera hit");
        }else{
            Input held=device==Device::Touch?Input{}:trigger;
            held.hold(B::Aim);input(held);
            check(d.arc.allowed,"controller assisted first contact");
        }
        double impact=d.arc.time;double elapsed=1./hz;
        if(w.options.toggle)input(trigger);else input();
        while(elapsed+1./hz<impact-.039){
            check(!s().down(Camera::Door),"travel time before impact");input();elapsed+=1./hz;
        }
        frames(.23);check(w.open()&&s().down(Camera::Door),"device hit");
        reload("device clear");
        std::cout<<"director "<<index(device)<<" "<<int(hz)<<"Hz checks="<<checks<<" clear at "<<time<<"s\n";
    }
};
int main(){
    for(Device d:{Device::Keys,Device::Xbox,Device::Touch}){
        Session player;player.device=d;player.hz=d==Device::Touch?30.:(d==Device::Keys?144.:60.);
        player.goFree(d!=Device::Xbox);
        if(d==Device::Xbox)player.exercise();
        player.breakLens();
    }
}
