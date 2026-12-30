#include "BTEEncounters.h"
namespace bte {
void World::boss(){
    auto& b=s.p.boss;V p=s.pos;V socket=playerSocket(b.stage);
    if(b.phase==Boss::Down)return;
    auto next=[&](Boss::Phase phase){b.phase=phase;b.clock=0.;};
    Rig rig=b.stage?Rig::ClawR:Rig::ClawL;
    V arm=collectorArm(b.stage);
    b.clock+=tick;s.clock.flashAge+=tick;
    switch(b.phase){
    case Boss::Seek:
        b.tip=arm+Z*(.21*std::sin(2.97*b.clock));
        if(b.clock>(b.stage?1.17:2.1)){next(Boss::NetAim);sound(Sound::Warning,arm);b.target=p;}
        break;
    case Boss::NetAim:
        if(b.clock<netFollow)b.target=p;
        if(b.clock>=netWarning){next(Boss::NetOut);b.net=arm;sound(Sound::Net,arm);}break;
    case Boss::NetOut:{
        // The retrieval net is blocked by real cover. The second arm changes the approach.
        V last=b.net;
        b.net=blend(arm,b.target+Z*.51,clamp(b.clock/.96));
        if(!clearLine(last,b.net)){
            sound(Sound::Knock,b.net);next(Boss::Reach);b.target=p;break;
        }
        if(horizontal(p,b.net)<netRadius&&std::abs(b.net.z-p.z-.74)<.88){
            fail(Cause::Net,"Tangled! Step away from the striped circle.");return;
        }
        if(b.clock>=.97){next(Boss::Reach);b.target=p;sound(Sound::Hydraulic,arm);}
        break;}
    case Boss::Reach:
        if(b.clock<clawFollow)b.target=p;
        else if(b.clock-tick<clawFollow){
            if(overSocket(b.target,b.stage))b.target=socket;
            sound(Sound::Latch,b.target,.66);
        }
        b.tip=arm+X*(.44*std::sin(b.clock*2.1));
        if(b.clock>=clawClose){
            next(Boss::Grab);sound(Sound::Warning,b.target);
        }
        break;
    case Boss::Grab:{
        b.tip=blend(arm,b.target+Z*.769,ease(b.clock/.68));
        const bool intoSocket=horizontal(socket,b.target)<.04;
        if(!intoSocket&&b.clock>.43&&distance(p+Z*.779,b.tip)<.92){
            fail(Cause::Net,"Duck away! Make the claw hit the glowing socket.");return;
        }
        if(b.clock>=clawFinish){
            if(intoSocket){
                next(Boss::Snag);s.clock.flashAge=0.;b.tip=anchors(rig).a;
                sound(Sound::Spark,b.tip);say("Stuck! Tie that wrist to the floor ring.",3.6);
            }else {s.clock.missedSockets=std::min(9,s.clock.missedSockets+1);next(Boss::Seek);}
        }
        break;}
    case Boss::Snag:
        b.tip=anchors(rig).a;
        if(tied(s.p,rig)){
            if(!s.mech(rig).stops&&s.mech(rig).attempt<=0.)lever(rig);
            if(s.mech(rig).stops){
                next(Boss::Exposed);s.clock.flashAge=0.;sound(Sound::Whirr,giantCable[b.stage]);changed();
            }
        }else if(s.hand.rig==rig)b.clock=std::max(0.,b.clock-tick);
        else if(b.clock>snagSeconds){
            next(Boss::Seek);
            s.clock.missedSockets=std::min(9,s.clock.missedSockets+1);
        }
        break;
    case Boss::Exposed:
        b.tip=anchors(rig).a;
        if(b.clock>1.93){lever(rig);b.clock=0.;}
        break;
    case Boss::Down:break;
    }
}
void World::lateTick(){
    auto& c=s.clock;auto& p=s.p;auto room=p.room;
    if(room==Room::Collector)boss();
    if(room==Room::Pursuit){
        if(s.pos.z<=canopy.z+.05&&s.pos.z>=canopy.z-.18&&
           footprint(s.pos,canopy.x,0,3.97,5.34)&&s.pose.motion==Motion::Ground){
            V to{21.09,s.pos.y*.45,-3.99};
            // Finish the awning rebound with a player-owned gutter catch window.
            advanceArc(toPoint(s.pos,to,1.37),to,1.37,Motion::Bounce,gutter);
            sound(Sound::Bounce,s.pos);
        }
        if(s.pos.z<-9.1&&std::abs(s.pos.y)>8.63){fail(Cause::Water,"Back to dry ground.");return;}
        bool sheltered=streetShelter(s.pos)&&openingHeight(c)<.8;
        bool detected=false;
        for(int i=0;i<2;++i){
            V drone=dronePlace(i,c.elapsed),look=droneLook(i,c.elapsed);
            V chest=s.pos+Z*1.08;
            if(!sheltered&&distance(chest,drone)<19.5&&
               ((chest-drone).unit().dot((look-drone).unit())>.909)&&clearLine(drone,chest)){
                detected=true;
                if(c.attention<.01)sound(Sound::Warning,drone);
            }
        }
        c.attention=clamp(c.attention+tick*(detected?.304:(p.cover?-1.95:-.748)));
        if(c.attention>=1.){fail(Cause::Sighting,"Drone spotted you. Move behind cover or take the canal.");return;}
        if(s.pos.x>43.67&&std::abs(s.pos.y)<4.78&&s.pose.motion==Motion::Ground)enter(Room::Bridge);
    }else if(room==Room::Bridge){
        c.wave+=tick;
        if(!p.signalled&&s.pos.x>.275){p.signalled=true;sound(Sound::Bell,guide);changed();}
        if(s.pos.z<-.65&&s.pose.motion==Motion::Air){fail(Cause::Water,"Use the yellow grips above the gap.");return;}
        if(!p.joined&&s.pos.x>12.37&&s.down(Camera::Tracker)&&c.hop>=2&&s.pose.motion==Motion::Ground){
            p.joined=true;c.wave=0.;sound(Sound::Cheer,s.pos);say("They made a path for you!",2.74);changed();
        }
    }else if(room==Room::Crossing){
        double previousSecond=c.elapsed-tick;
        c.travel=clamp(c.elapsed/voyage);
        s.pos=passenger(c.travel,s.pose.start);
        s.yaw=boatYaw(c.travel)+pi*.5*(1.-ramp(c.elapsed,2.99,boarding))-pi*.5*ramp(c.elapsed,boarding+passage,boarding+passage+.6)*(1.-ramp(c.elapsed,voyage-.43,voyage));
        for(double beat:{.39,.78,1.17,1.61,1.87,2.13,2.39,2.65,2.9})
            if(beat>previousSecond&&beat<=c.elapsed)sound(Sound::Step,s.pos,.44);
        if(previousSecond<boarding&&c.elapsed>=boarding)sound(Sound::Knock,s.pos,.44);
        if(previousSecond<boarding+passage&&c.elapsed>=boarding+passage)sound(Sound::Bell,s.pos,.31);
        if(c.elapsed+1.e-8>=voyage)enter(Room::Island);
    }else if(room==Room::Island)settlement();
}
V World::candidate()const{
    V p=s.pos+aim(s.yaw)*1.62;
    return {std::round(p.x*4.)*.25,std::round(p.y*4.)*.25,0.};
}
bool World::canPlace()const{
    auto& h=s.p.home;V p=candidate();
    if(s.room()!=Room::Island||!h.owned||s.hand.mode!=Work::Placing||
       (!h.packed&&!s.movingChest)||!spotForChest(p,h.expanded))return false;
    return clearLine(s.pos+Z*1.2,p+Z*.68,true);
}
bool World::homeAction(const Node& n){
    using K=Kind;
    if(s.room()!=Room::Island)return false;
    auto& h=s.p.home;Sound fx=Sound::Knock;
    if(!h.owned&&n.key.kind!=K::Deed&&n.key.kind!=K::Light)return reject("Claim Arthur's plot at the sign.");
    switch(n.key.kind){
    case K::Deed:
        if(h.owned)return false;
        h.owned=true;fx=Sound::Bell;say("Your own piece of the island!",3.);break;
    case K::Branch:
        if(h.harvest&(1<<n.key.item))return false;
        h.harvest|=1<<n.key.item;h.timber+=2;fx=Sound::Rustle;say("Two pieces of timber.");break;
    case K::Tools:h.tools=true;fx=Sound::Latch;break;
    case K::Light:h.lantern=!h.lantern;fx=Sound::Click;break;
    case K::Plan:
        if(!h.tools)return reject("Open the red toolbox first.");
        h.plan=true;fx=Sound::Page;say("Chest plan. Three pieces of timber and the brass hinges.",4.);break;
    case K::Build:
        if(!h.plan||h.chest)return false;
        if(!h.packed){
            if(h.timber<3)return reject("Gather three pieces of timber.");
            h.timber-=3;h.used+=3;h.packed=true;fx=Sound::Hammer;
        }
        s.hand.mode=Work::Placing;s.movingChest=false;s.angle=0.;s.placement=candidate();
        say("Walk to open ground. Rotate, then place the chest.",4.2);break;
    case K::Blueprint:
        if(!h.expanded||!h.rested||h.roofed||!idle(s))return false;
        s.awningPreview=true;fx=Sound::Page;say("A roof costs four timber. Put the plan away to cancel.",4.4);break;
    case K::Fold:
        if(!s.awningPreview)return false;
        s.awningPreview=false;fx=Sound::Page;break;
    case K::Plank:
        if(!s.awningPreview||!h.expanded||!h.rested||h.roofed||!idle(s))return false;
        if(h.timber<4){
            s.awningPreview=false;collect();return reject("Pick up two bundles. Come back with four timber.");
        }
        for(int k:{-1,1})if(horizontal(canopyPost(k),s.pos)<.397)
            return reject("Stand clear of the two roof posts.");
        if(s.pos.z>.61)return reject("Stand on the grass first.");
        s.awningPreview=false;h.timber-=4;h.used+=4;h.roofed=true;
        fx=Sound::Hammer;say("A dry spot for the tools. Thanks, Arthur.",4.);break;
    case K::Move:
        if(!h.chest)return false;
        s.hand.mode=Work::Placing;s.movingChest=true;s.angle=h.angle;s.placement=candidate();fx=Sound::Slide;break;
    case K::Place:
        if(!canPlace())return reject("Pick clear ground inside your boundary.");
        h.packed=false;h.chest=true;h.at=candidate();h.angle=s.angle;
        s.movingChest=false;s.hand={};fx=Sound::Hammer;break;
    case K::Stow:
        if(!h.timber)return reject("Gather some wood first.");
        --h.timber;++h.stash;h.stored=true;fx=Sound::Latch;break;
    case K::Retrieve:
        if(!h.stash)return false;
        --h.stash;++h.timber;fx=Sound::Pickup;break;
    case K::Expand:
        if(h.expanded)return false;
        if(h.timber<3)return reject("Three pieces of timber extend the boundary.");
        h.timber-=3;h.used+=3;h.expanded=true;fx=Sound::Hammer;break;
    case K::Fire:h.fire=!h.fire;fx=h.fire?Sound::Ember:Sound::Splash;break;
    case K::Bed:
        if(!h.chest||!h.stash)return reject("Keep a piece of wood in your new chest first.");
        if(!idle(s)||s.pos.x<15.1||std::abs(s.pos.y+2.63)>1.39)
            return reject("Walk into the tent to the rolled bedding.");
        // The deed and respawn are committed first. The rest beat is never
        // replayed on resume and cannot advance an inventory interaction.
        h.rested=true;h.respawn=sleepHere;s.pos=sleepHere;s.vel={};s.yaw=pi;
        s.clock.rest=sleepTime;s.clock.wave=0.;
        sound(Sound::Rustle,s.pos,.81);say("Home at last. Rest up, little one.",4.5);
        changed();return true;
    default:return false;
    }
    contact(n.p,fx);changed();return true;
}
void World::settlement(){
    if(s.pos.z<-.71){fail(Cause::Water,"Back to the jetty. Your things are safe.");return;}
    if(s.awningPreview&&(!idle(s)||horizontal(s.pos,canopyPlan)>2.46)){
        s.awningPreview=false;say("Roof plan put away. You kept your timber.");
    }
    if(s.p.home.rested)s.clock.wave+=tick;
}
}
