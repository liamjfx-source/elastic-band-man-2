#include "Finish.h"
#include "Core/BTEScreen.h"
using namespace run;
namespace {
struct Signals:EndToEnd{
    int stripes=0,corners=0,jaws=0,timers=0,pausedClock=0,offscreen=0;
    ui::Layout screen{};
    Director pad{};
    void cue(Threat::Shape shape){
        auto value=threat(s());
        check(value.shape==shape,"wrong signal shape "+std::to_string(shape));
        pad.device=Device::Touch;pad.track(w);
        screen.size(1024,768);
        screen.render(w,pad,{});
        auto has=[&](const std::string& name){
            for(auto& draw:screen.graphics)if(draw.kind==ui::Ink::Type&&draw.words==name)return true;
            return false;
        };
        if(shape==Threat::Snared||shape==Threat::SocketFree){
            check(has("Tie")&&has("Plug"),"order is visible");
            if(shape==Threat::Snared){
                check(has("Time held")==value.holding,"visible clock state");++timers;
            }else check(has("Plug open"),"power exposed");
            return;
        }
        if(shape==Threat::Clear)return;
        // Test the real HUD, independent of colour, at the actual player lens.
        int small=0,angled=0,solid=0;
        for(auto& item:screen.graphics)if(item.kind==ui::Ink::Line){
            if(item.r==3.)++small;
            if(item.r==4.){
                if(item.box.x!=item.box.w&&item.box.y!=item.box.h)++angled;
                else ++solid;
            }
        }
        if(shape==Threat::Stripes){check(small>=12,"following stripes");++stripes;}
        if(shape==Threat::Corners){check(solid==8,"fixed brackets");++corners;}
        if(shape==Threat::Jaws){check(angled>=4,"closing chevrons");++jaws;}
        if(value.net)check(has("NET"),"identifiable net");
        if(value.linked)check(overSocket(s().p.boss.target,s().p.boss.stage),"ring cue outside range");
    }
    void watch(){
        continuous=true;lab(true,false);w.options.lowerMotion=true;w.options.assist=false;
        pad.reset(w);
        check(overSocket(playerSocket(0)+Y*1.219,0)&&!overSocket(playerSocket(0)+X*1.221,0),"true capture radius");
        go(.52,-2.68,true);go(3.37,-2.68,true);go(4.6,-3.2,true);phase(Boss::NetAim,.28);
        cue(Threat::Stripes);
        while(s().p.boss.clock<netFollow)wait(tick);
        check(s().p.boss.clock-netFollow<=tick,"net follow duration");
        auto locked=threat(s()).ground;
        cue(Threat::Corners);
        wait(.22,{X,true});
        check(distance(locked,threat(s()).ground)<1.e-8,"late net tracking");
        auto front=pad.lens;
        pad.lens={origin(Room::Collector)+s().pos+Z*1.3,origin(Room::Collector)+s().pos+Z*1.3+X,62.};
        screen.render(w,pad,{});
        for(auto& draw:screen.graphics)if(draw.kind==ui::Ink::Line&&draw.r==7.)++offscreen;
        check(offscreen>=2,"offscreen net has arrow");pad.lens=front;
        go(4.6,-1.73,true);phase(Boss::Reach);cue(Threat::Stripes);
        go(4.6,-2.988,true);cue(Threat::Stripes);
        check(threat(s()).linked,"inside socket");
        while(s().p.boss.clock<clawFollow)wait(tick);
        check(s().p.boss.clock-clawFollow<=tick,"claw follow duration");
        cue(Threat::Corners);check(threat(s()).linked,"lock on socket");
        wait(.309,{-X,true});cue(Threat::Corners);
        check(distance(threat(s()).ground,playerSocket(0))<.001,"locked claw no longer follows");
        while(s().p.boss.phase==Boss::Reach)wait(tick);
        double close=time;cue(Threat::Jaws);
        wait(.643);cue(Threat::Jaws);
        while(s().p.boss.phase==Boss::Grab)wait(tick);
        check(time-close>=clawFinish-1.e-6&&time-close<clawFinish+tick,"separate closure interval");
        cue(Threat::Snared);check(!w.get(K::Cable),"plug hidden at jam");
        double remaining=threat(s()).remaining;
        go(4.6,-3.2,true);wait(.518);
        check(threat(s()).remaining<remaining,"shrinking warning");
        key(Action::Select);use({K::First,Rig::ClawL});
        remaining=threat(s()).remaining;cue(Threat::Snared);
        for(int i=0;i<64;++i){
            wait(.41);++pausedClock;
            check(threat(s()).remaining==remaining&&!w.get(K::Cable),"first hook protects thinking time");
        }
        use({K::Second,Rig::ClawL},.55);
        check(!w.get(K::Cable),"wound loop still unsafe");
        use({K::Second,Rig::ClawL});phase(Boss::Exposed);
        cue(Threat::SocketFree);
        check(w.get(K::Cable),"plug after successful hold");
        std::cout<<"Collector cues: "<<stripes<<" tracking, "<<corners<<" locked, "<<jaws<<" closing, "
                 <<timers<<" jam, "<<pausedClock<<" held timer, "<<offscreen<<" arrow strokes, "
                 <<checks<<" checks\n";
    }
};
}
int main(){Signals{}.watch();}
