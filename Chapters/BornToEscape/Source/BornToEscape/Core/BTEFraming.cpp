#include "BTEDirector.h"
namespace bte {
Lens translateLens(Lens a,V p){a.eye+=p;a.look+=p;return a;}
void Director::orbit(const World& w,double dt){
    const auto& s=w.state();
    if(s.intro()){lens=worldLens(frame(s.movie,w.options.lowerMotion));return;}
    const V feet=s.pos;
    V offset=origin(s.room());
    if(s.room()==Room::Chamber&&!s.p.free){
        V pivot=feet+V{0,0,1.28};
        V gaze=aim(yaw,pitch);
        if(zoomHome<1.e-6){lens=initialView;return;}
        V wanted=pivot-gaze*1.15+Y.spun(yaw)*.215+Z*.077;
        auto eye=w.cameraSafe(pivot,wanted);
        lens={eye,pivot+gaze*2.,78.};return;
    }
    if(s.room()==Room::Training&&s.lesson.direction){
        // The travelling shoulder is inside the cage even above the gym ceiling.
        // Keep the control and the lit floor marks in sight during the descent.
        const double glide=w.options.lowerMotion?.0:.16*ramp(feet.z,.03,3.71);
        lens=translateLens({feet+V{-.933,.666,1.726},feet+V{1.97,-.303,1.203+glide},87.},offset);
        return;
    }
    if(s.room()==Room::Training&&s.pose.motion==Motion::Roll){
        // An end-on view through the opening, between the two padded posts.
        lens=translateLens({{11.868,4.36,.935},{15.4,4.36,.706},63.},offset);
        return;
    }
    if(s.resting()){
        double time=sleepTime-s.clock.rest;
        double lower=ramp(time,.08,1.29)*(1.-ramp(time,3.72,sleepTime));
        V eye=sleepHere+V{-1.649,-1.421,1.727};
        if(!w.options.lowerMotion)eye+=V{.26,.135,-.314}*lower;
        lens=translateLens({eye,sleepHere+V{.176,0,1.21-.71*lower},64.},offset);
        return;
    }
    if(s.room()==Room::Crossing){
        double u=s.clock.travel;
        V centre=feet+Z*1.07;
        double q=underway(u);
        V hull=boatAt(u);
        auto deck=[&](V p){return hull+p.spun(boatYaw(u));};
        Lens art;
        if(s.clock.elapsed<boarding){
            // Looking back across the stairs from out over the quay.
            V eye=blend(V{-2.03,1.361,8.441},V{-4.12,3.146,4.037},u*4.2);
            art={eye,centre-V{.16,-.42,.106},52.};
        }else if(w.options.lowerMotion){
            art={deck({-5.686,6.04,4.738}),centre+Z*.18,68.};
        }else if(q<.255){
            // Rain and the yellow of the oilskin against the last lamps.
            art={deck({5.69-q*4.,4.81+q*9.,2.218}),deck({-1.18,0,1.364}),62.};
        }else if(q<.584){
            // A low broadside as the cloud breaks on the bow.
            art={deck({-1.1-q*4.,5.81-.471*q,1.43+.947*q}),deck({-.167,0,1.043}),69.};
        }else if(q<.86){
            // Over Arthur's shoulder. Leave room on screen for his hand.
            art={deck({-2.41,-.56,2.138}),deck({7.7,.184,1.18}),80.};
        }else{
            V behind=deck({-5.632,-5.052,4.48});
            art={behind,blend(hull+V{1.132,-1.84,1.68},centre,handOver(u)),67.};
        }
        if(u*voyage>boarding+passage){
            double t=handOver(u);
            art.eye=blend(art.eye,coastOffset+V{-3.184,.395,2.03},t);
            art.look=blend(art.look,coastOffset+V{4.769,0,.663},t);
            art.fov=blend(art.fov,75.,t);
        }
        lens=translateLens(art,offset);return;
    }
    bool slingMode=loaded(s.hand.mode);
    V pivot=feet+Z*1.31;
    double distanceBack=boom;
    double side=.395;
    double spin=yaw,elevation=pitch,FOV=75.;
    if(slingMode){
        spin=s.hand.yaw*.91;elevation=clamp(s.hand.pitch*.43-.174,-.24,.29);
        distanceBack=1.78;side=.725;FOV=64.;
        if(s.hand.rig==Rig::Giant){elevation=.108;distanceBack=4.21;FOV=91.;}
    }
    if(stretching){elevation=-.245;distanceBack=3.89;FOV=80.;}
    if(s.room()==Room::Pursuit&&std::abs(feet.y)<3.05&&!stretching){
        const double descend=ramp(feet.x,36.417,38.43)*(1.-ramp(feet.x,42.07,43.754))*ramp(std::cos(spin),.27,.841);
        elevation=blend(elevation,clamp(elevation-.672,-1.04,-.761),descend);
        distanceBack=blend(distanceBack,2.928,descend);
    }
    if(s.pose.motion==Motion::Giant){elevation=.09;distanceBack=5.;}
    auto forward=aim(spin,elevation);
    auto right=Y.spun(spin);
    auto trailing=pivot-forward*distanceBack+right*side;
    V safeEye=w.cameraSafe(pivot,trailing);
    if(distance(safeEye,pivot)<.95){
        // At the back wall first try a shoulder looking out, then ease to first person.
        V lookSide=pivot+right*side+Z*.21;
        V safe=w.cameraSafe(pivot,lookSide);
        V second=w.cameraSafe(safe,trailing);
        if(distance(pivot,second)>.76)safeEye=second;
        else safeEye=safe;
    }
    V look=pivot+forward*4.52+Z*.21;
    if(slingMode){
        look=w.launchSpot()+aim(s.hand.yaw,s.hand.pitch*.71)*6.1;
        if(s.hand.rig==Rig::Giant)look=w.launchSpot()+V{3.8,0,2.37};
    }
    if(stretching)look=blend(look,aimHere+Z*.61,.68);
    if(s.pose.motion==Motion::Giant&&s.pose.duration>0)look=pivot+aim(spin,clamp(s.vel.z-g*s.pose.elapsed,-5.,4.)*.085)*4.;
    if(s.room()==Room::Bridge&&s.p.joined&&!s.p.offer&&horizontal(feet,guide)<3.25
           &&zoomHome<=0&&s.pose.motion==Motion::Ground){
        // Keep the gap through the greeters clear for Arthur's return wave.
        V toward=(guide-feet).flat().unit();
        if(toward.len2()<.1)toward=X;
        V flank=Z.cross(toward);
        double kneel=s.p.met?ramp(s.clock.wave,0.,.82):0.;
        if(s.p.waved)kneel=1.;
        if(feet.x<guide.x-.12){
            safeEye=w.cameraSafe(pivot,feet-toward*1.742+flank*1.062+Z*(1.64-.27*kneel));
            look=blend(feet,guide,.82)-flank*.185+Z*(1.412-.351*kneel);
            FOV=57.;
        }
    }
    Lens dest=translateLens({safeEye,look,FOV},offset);
    if(dt>0&&dt<.1&&distance(lens.eye,dest.eye)<2.68){
        double a=1.-std::exp(-dt*18.);
        dest.eye=offset+w.cameraSafe(pivot,blend(lens.eye,dest.eye,a)-offset);
        dest.look=blend(lens.look,dest.look,a);
        dest.fov=blend(lens.fov,dest.fov,a);
    }
    lens=dest;
}
void Director::turn(const World& w,int sign){
    std::vector<Key> options;
    Key current=primary(w);
    for(auto& n:w.nodes())if(w.reachable(n))options.push_back(n.key);
    if(options.empty()){selected={};return;}
    auto spot=std::find(options.begin(),options.end(),current);
    int n=int(options.size()),k=int(spot-options.begin());
    selected=options[(k==n?0:(k+sign+n)%n)];linger=8.;
}
Key Director::primary(const World& w)const{
    const auto& s=w.state();
    if(s.intro()||!s.active())return {};
    if(s.hand.mode==Work::Placing)return Kind::Place;
    if(loaded(s.hand.mode))return {Kind::Sling,s.hand.rig};
    if(selected&&linger>0){
        if(const Node* n=w.get(selected);n&&w.reachable(*n))return selected;
    }
    auto tip=w.hint();auto* cue=w.get(tip.key);
    bool deliberate=zoomHome>0&&!task(s.hand.mode);
    if(cue&&w.reachable(*cue)&&!deliberate)return tip.key;
    if(s.hand.mode==Work::Draping||s.hand.mode==Work::Wound){
        if(s.hand.rig==Rig::Blower&&!s.hand.guided)return {Kind::Guide,s.hand.rig};
        return {s.hand.reverse?Kind::First:Kind::Second,s.hand.rig};
    }
    if(s.hand.mode==Work::Selected&&isEnd(tip.key.kind))return tip.key;
    V eye=lens.eye-origin(s.room()),dir=(lens.look-lens.eye).unit();
    if(deliberate){
        auto picked=w.focus(eye,dir,false);if(picked)return picked;
    }
    if(cue&&w.reachable(*cue))return tip.key;
    return w.focus(eye,dir,false);
}
void Director::updatePrompt(const World& w){
    auto& ui=prompt;ui={};
    auto& s=w.state();ui.tip=w.hint();
    if(s.intro()||s.paused||s.lesson.direction)return;
    ui.target=primary(w);auto* n=w.get(ui.target);
    for(const auto& k:w.nodes())if(w.reachable(k))++ui.nearby;
    ui.focusable=n&&w.reachable(*n);
    if(ui.focusable)ui.action=w.verb(ui.target);
    // Select the label after the input mode and the gesture are known. The
    // physical trigger is shared. The on-screen verbs are deliberately distinct.
    const auto name=[&](Button b){return std::string(glyph(device,b));};
    const bool touch=device==Device::Touch;
    const bool reachForLoop=ui.target.kind==Kind::Vice&&s.p.clamp&&ui.focusable;
    if(reachForLoop){
        ui.tip.objective="Tap "+name(Button::Interact)+" to reach through.";
        ui.tip.extra=touch?"Tap the hand button once.":"Tap "+name(Button::Interact)+" once. Your arm reaches for the clamp.";
        if(touch)ui.action="Use";
    }
    if(ui.target.kind==Kind::Release&&s.safe(Rig::Cuff))
        ui.tip.extra="Find the open cuff. Tap "+name(Button::Interact)+".";
    if(ui.target.kind==Kind::Drill&&ui.target.item==index(Lesson::Reach))
        ui.tip.objective="Tap "+name(Button::Interact)+" to reach the switch.";
    if((s.room()==Room::Training&&s.lesson.choose==index(Lesson::Stretch)&&idle(s))||
       (s.room()==Room::Pursuit&&s.pos.x>22.28&&s.pos.x<27.91&&s.pos.z> -2.&&idle(s))){
        const std::string key=name(Button::Pull);
        ui.tip.objective=(w.options.toggle?"Tap ":"Hold ")+key+" to aim a stretch.";
        ui.tip.extra=(touch?"Drag to aim. ":"Aim for the landing ring. ")+
            (w.options.toggle?"Tap "+key+" again.":"Let go of "+key+" to fly.");
    }
    auto* guideNode=w.get(ui.tip.key);
    if(guideNode&&s.hand.mode!=Work::Placing){
        ui.marker=true;ui.guidePoint=guideNode->p;
    }else if(w.open()&&index(s.room())<index(Room::Collector)){
        ui.marker=true;ui.guidePoint={gate,0,1.31};
    }else if(s.room()==Room::Training){
        if(s.lesson.choose==index(Lesson::Stretch)){ui.marker=true;ui.guidePoint=practicePad+Z*.12;}
        if(s.lesson.choose==index(Lesson::Jump)){ui.marker=true;ui.guidePoint={4.89,0,.69};}
    }else if(s.room()==Room::Pursuit){ui.marker=true;ui.guidePoint={45.,0,2.26};}
    if(selected&&n&&ui.focusable){ui.marker=true;ui.guidePoint=n->p;}
    if(s.hand.mode==Work::Free&&!selected&&ui.tip.chooseLoop){
        ui.action="Choose a spare loop";ui.button=Button::Loop;ui.focusable=false;ui.target={};
    }else if(loaded(s.hand.mode)){
        ui.button=Button::Pull;
        std::string key=touch?"Pull":name(Button::Pull);
        bool drawing=s.hand.mode==Work::Drawing;
        ui.action=drawing?(w.options.toggle?"Tap to release":"Let go to launch"):
            (w.options.toggle?"Tap to pull":"Hold to pull");
        if(s.hand.rig!=Rig::Giant){
            ui.tip.objective=w.options.toggle?
                (drawing?"Aim, then tap "+(touch?std::string("Release"):key)+".":"Tap "+key+" to pull."):
                (drawing?"Aim the dots. Let go to fire.":"Hold "+key+", aim, then let go.");
            ui.tip.extra=w.options.toggle?"Wait for the arc to grow. Cancel keeps the ball.":
                "Keep holding until the dots reach farther. Cancel keeps the ball.";
        }
    }else if(stretching){
        ui.button=Button::Pull;
        ui.action=arc.allowed?(w.options.toggle?"Tap again to fly":"Let go to fly"):"Find a clear landing";
        ui.tip.objective=arc.allowed?
            (w.options.toggle?"Tap "+name(Button::Pull)+" again to fly.":"Let go of "+name(Button::Pull)+" to fly."):
            "Aim at a clear landing.";
        ui.tip.extra=touch?"Drag to aim. Cancel to stay here.":"Move your view to place the landing ring.";
    }else if(ui.focusable&&ui.target.kind==Kind::Hook)ui.button=Button::Grip;
    else if(ui.focusable&&isEnd(ui.target.kind)&&s.hand.mode==Work::Free&&!tied(s.p,n->rig()))
        ui.button=Button::Loop;
    if((help||(w.options.hints&&(w.failures()>=2||s.clock.missedSockets>=2||s.hintAge>14.||(reachForLoop&&attempts>=2))))&&!s.recover)ui.hint=ui.tip.extra;
    if(s.hand.mode==Work::Placing){ui.action=w.canPlace()?"Place chest":"Find open ground";ui.button=Button::Interact;}
}
}
