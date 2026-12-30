#include "BTEDirector.h"
namespace bte {
void Director::reset(World& w){
    Device d=device;Panel mix=menu;
    *this=Director{};
    device=d;menu=mix;
    menu.open=menu.confirmQuit=menu.teach=menu.requestQuit=menu.requestSave=false;
    menu.page=-1;menu.replay=-1.;menu.quitWarning=false;
    track(w);
}
void Director::track(const World& w,double dt){
    const auto& s=w.state();
    if(s.room()!=set||wasIntro!=s.intro()){
        const bool landing=set==Room::Collector&&s.room()==Room::Pursuit;
        const bool bridge=set==Room::Pursuit&&s.room()==Room::Bridge;
        if(!bridge){yaw=0.;pitch=-.196;}
        if(!landing&&!bridge)dt=0.;
        zoomHome=linger=0.;selected={};help=false;arc={};
        stretching=pulled=aimLock=false;
        set=s.room();wasIntro=s.intro();
    }
    if(!s.active()||(!idle(s)&&!loaded(s.hand.mode))){
        stretching=false;pulled=aimLock=false;
    }
    if(stretching)aimAtFloor(w);
    else if(loaded(s.hand.mode))arc=w.preview();
    else arc={};
    orbit(w,dt);updatePrompt(w);
}
void Director::aimAtFloor(const World& w){
    auto& s=w.state();
    V probe=s.pos+aim(yaw)*range;
    probe.z=w.floor(probe);
    if(w.options.assist&&s.room()==Room::Training&&horizontal(probe,practicePad)<1.37)
        probe=practicePad;
    aimHere=probe;
    arc=w.travel(probe);
}
void Director::steer(World& w,const Input& in,double dt){
    using B=Button;
    const auto& s=w.state();
    double az=clamp(in.yaw,-1.,1.)*menu.sensitivity;
    double el=clamp(in.pitch,-1.,1.)*menu.sensitivity;
    bool motion=std::abs(az)+std::abs(el)>.001;
    if(s.room()==Room::Chamber&&s.p.clamp){
        if(in.hit(B::Grip)||in.hit(B::Loop)||in.hit(B::Jump)||in.hit(B::Pull))
            attempts=std::min(2,attempts+1);
        if(in.hit(B::Interact)&&primary(w).kind==Kind::Vice)attempts=0;
    }
    linger=std::max(0.,linger-dt);zoomHome=std::max(0.,zoomHome-dt);
    if(linger<=0||motion){linger=0;selected={};}
    if(in.hit(B::ToggleHint))help=!help;
    if(in.hit(B::Back)){
        selected={};help=false;relax(w);
        if(s.hand.mode!=Work::Free||s.awningPreview)w.act({Action::Cancel});
        return;
    }
    if(loaded(s.hand.mode)){
        if(motion){w.aimBy(az*.44,el*.44);aimLock=false;}
        if(in.hit(B::Aim)&&w.options.assist&&s.hand.rig!=Rig::Giant){
            aimLock=w.act({Action::Assist});
        }
    }else{
        yaw=std::remainder(yaw+az,2.*pi);
        if(stretching)range=clamp(range+el*9.1-in.zoom,1.24,14.);
        else {
            pitch=clamp(pitch+el,-1.01,.83);
            boom=clamp(boom+in.zoom,1.28,5.86);
        }
        if(motion)zoomHome=2.36;
        if(s.room()==Room::Chamber&&!s.p.free){
            yaw=clamp(yaw,-.98,.98);pitch=clamp(pitch,-.656,.492);
        }
        if(in.hit(B::Center)){
            const Node* goal=w.get(w.hint().key);
            yaw=goal?bearing(goal->p-s.pos):s.yaw;
            pitch=-.196;zoomHome=0;selected={};linger=0;
        }
        if(in.hit(B::Next)||in.hit(B::Prev))turn(w,in.hit(B::Next)?1:-1);
    }
    if(in.hit(B::Return)&&s.room()==Room::Training){w.act({Action::LeaveTraining});return;}
    if(in.hit(B::Loop)){
        if(s.hand.mode==Work::Placing)w.act({Action::Rotate});
        else w.act({Action::Select});
        linger=zoomHome=0.;selected={};return;
    }
    if(in.hit(B::Jump)&&!stretching)w.act({Action::Jump});
    if(in.hit(B::Grip)&&idle(s)){
        Key choice=primary(w);
        const Node* grip=w.get(choice);
        if(!grip||(choice.kind!=Kind::Hook&&choice.kind!=Kind::Ladder)||!w.reachable(*grip)){
            grip=nullptr;
            for(auto& n:w.nodes())if((n.key.kind==Kind::Hook||n.key.kind==Kind::Ladder)&&w.reachable(n)){
                if(!grip||distance(s.pos,n.p)<distance(s.pos,grip->p))grip=&n;
            }
        }
        if(grip)w.use(grip->key);
        return;
    }
    bool down=in.hit(B::Pull);
    bool release=(previous&bit(B::Pull))&&!(in.held&bit(B::Pull));
    bool single=in.hit(B::Interact)&&loaded(s.hand.mode);
    bool toggle=w.options.toggle||single;
    bool finish=(toggle&&(down||single))||(!toggle&&release);
    if(stretching){
        if(finish){
            aimAtFloor(w);
            w.stretchTo(aimHere);stretching=false;
        }
        return;
    }
    if(s.hand.mode==Work::Drawing){
        drawAge+=dt;
        if(aimLock&&s.hand.draw<1.&&!motion&&!w.preview().allowed)aimLock=w.act({Action::Assist});
        if(finish){w.act({Action::Loose});pulled=aimLock=false;}
        return;
    }
    if(single||down){
        if(s.hand.mode==Work::Loaded){
            if(w.act({Action::Draw})){pulled=true;drawAge=0.;aimLock=false;}
        }else if(idle(s)&&!(s.room()==Room::Chamber&&!s.p.free)){
            stretching=true;range=5.85;aimAtFloor(w);
        }
        return;
    }
    if(in.hit(B::Interact)){
        if(!selected&&s.hand.mode==Work::Free&&w.hint().chooseLoop){
            w.act({Action::Select});return;
        }
        auto k=primary(w);
        if(k){
            auto* n=w.get(k);
            if(n&&isEnd(k.kind)&&s.hand.mode==Work::Free&&!tied(s.p,n->rig())){
                w.act({Action::Select});
            }else if(w.use(k))help=false;
        }
        zoomHome=0.;linger=0.;selected={};
    }
}
void Director::drive(World& w,Input in,double dt){
    if(!std::isfinite(dt)||dt<0)return;
    if(!in.move.finite()||!std::isfinite(in.yaw)||!std::isfinite(in.pitch)||!std::isfinite(in.zoom))in={};
    in.pressed|=(in.held&~previous);
    device=in.device;
    if(handsOff){
        handsOff=in.held!=0;in.pressed=0;in.held=0;in.move={};
    }
    if(menu.open){
        if(menu.replay>=0.&&(menu.replay+=std::min(.25,dt))>=tapeLength)menu.replay=-1.;
        stepMenu(w,in);
    }
    else if(in.hit(Button::Menu))focusLost(w);
    else if(w.state().intro()){
        if(in.hit(Button::Skip)){filmSkipped=w.act({Action::Skip});handsOff=true;}
        else w.advance(dt);
    }else if(w.state().leaving()&&!w.state().paused){
        // The two decisions have distinct buttons. No movement or auto-repeat
        // may confirm either choice, including the input that opened the panel.
        if(in.hit(Button::Back)||in.hit(Button::Confirm)){
            bool stay=in.hit(Button::Back);
            w.act({stay?Action::Stay:Action::Continue});
            handsOff=true;selected={};help=false;
        }
    }else if(!w.state().paused){
        if(w.state().room()==Room::Crossing||w.state().resting()){
            if(in.hit(Button::Skip)){w.act({Action::Skip});handsOff=true;}
            in.move={};
        }else if(w.state().active())steer(w,in,dt);
        w.advance(dt,{stretching?V{}:in.move.flat().spun(yaw),in.run});
        if(w.state().leaving()){relax(w);handsOff=true;}
    }
    previous=in.held;
    if(!w.state().paused)track(w,dt);
}
}
