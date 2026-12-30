#include "BTEWorld.h"
namespace bte {
double World::strain(Rig r,bool guided)const{
    auto a=anchors(r);double span=a.span(guided);
    if(!a.launcher)span+=s.mech(r).travel*.34;
    if(s.hand.rig==r&&loaded(s.hand.mode)){
        auto pull=pullPoint();span=distance(a.a,pull)+distance(a.b,pull);
    }
    return span/a.relaxed-1.;
}
Tension World::quality(Rig r,bool guided)const{
    if(r==Rig::None||rigRoom(r)!=s.room())return Tension::Blocked;
    auto a=anchors(r);double k=strain(r,guided);
    if(guided?(!a.useGuide||!clearLine(a.a,a.guide,true)||!clearLine(a.b,a.guide,true)):
       !clearLine(a.a,a.b,true))return Tension::Blocked;
    if(k<.09)return Tension::Loose;
    if(k>1.25)return Tension::Excess;
    return Tension::Sound;
}
bool World::bind(const Node& n){
    Rig r=n.rig();auto& m=s.p.mechanisms[index(r)];auto& h=s.hand;
    if(m.tied)return unbind(n);
    if(m.caught)return reject("The safety catch already holds it.");
    if(m.attempt>0||m.held)return reject("Let the mechanism settle first.");
    if(r==Rig::Truck&&(!s.p.locked||s.clock.cart<.99))return reject("Park the trolley and lock its wheels.");
    if(h.mode==Work::Free)return act({Action::Select});
    if(h.mode==Work::Selected){
        if(!isEnd(n.key.kind))return reject("Start on the lever or hook.");
        h.rig=r;h.reverse=n.key.kind==Kind::Second;h.mode=Work::Draping;
        contact(n.p,Sound::Click);return true;
    }
    if(h.rig!=r)return reject("The two ends belong to different machines.");
    if(n.key.kind==Kind::Guide&&h.mode==Work::Draping){
        h.guided=!h.guided;contact(n.p,Sound::Unwind);return true;
    }
    if(!isEnd(n.key.kind)||h.reverse==(n.key.kind==Kind::Second))
        return reject("Follow the loop to the other end.");
    if(h.mode!=Work::Draping&&h.mode!=Work::Wound)return false;
    auto q=quality(r,h.guided);
    if(q==Tension::Blocked)return reject("The loop would go through something.");
    if(q==Tension::Excess)return reject("Too tight. Move the ends closer.");
    if(q==Tension::Loose)return reject(r==Rig::Blower?"Slack. Pass round the guide wheel.":"Too loose.");
    if(h.mode==Work::Draping){
        h.mode=Work::Wound;h.wound=0;contact(n.p,Sound::Pull);return true;
    }
    if(h.wound<1.)return reject("Let the loop wind round.");
    if(!s.p.spare)return reject("Refill your loops.");
    --s.p.spare;m.tied=true;m.guided=h.guided;m.ring=.52;h={};
    contact(n.p,Sound::Snap);say(sling(r)?"Sling ready.":"Held tight.",1.4);changed();return true;
}
bool World::danger(Rig r)const{
    const auto& m=s.mech(r);
    if(m.attempt>0||m.held)return true;
    if(m.caught)return false;
    switch(r){
    case Rig::Cuff:return s.p.free;
    case Rig::West:case Rig::East:return s.pos.x>5.35&&s.pos.x<9.88;
    case Rig::Laser:case Rig::Blower:case Rig::Platform:case Rig::Belt:case Rig::Burner:return s.pos.x>4.6;
    case Rig::Inlet:return s.clock.flood||s.p.opened;
    case Rig::ClawL:case Rig::ClawR:return s.p.boss.phase==Boss::Exposed||s.p.boss.phase==Boss::Snag;
    case Rig::Catch:return s.clock.falling;
    default:return loaded(s.hand.mode);
    }
}
bool World::unbind(const Node& n){
    if(!isEnd(n.key.kind))return reject("Choose one of the tied hooks.");
    Rig r=n.rig();auto& m=s.p.mechanisms[index(r)];
    if(!m.tied||s.hand.mode!=Work::Free)return reject("Put down what you are holding first.");
    if(danger(r))return reject("Under load. Leave the danger area or lock the safety catch.");
    if(s.p.spare>=capacity)return reject("Your reel is full. Use another loop first.");
    m.tied=m.guided=false;m.ring=0;++s.p.spare;contact(n.p,Sound::Unwind);changed();return true;
}
void World::setCatch(Rig r){
    auto& m=s.p.mechanisms[index(r)];m.caught=true;m.held=false;m.attempt=m.travel=0.;
}
bool World::lever(Rig r,bool sustained){
    auto& m=s.p.mechanisms[index(r)];
    if(m.caught||m.attempt>0||m.held)return false;
    m.held=sustained;++m.tries;m.attempt=.82;m.ring=.73;
    sound(Sound::Hydraulic,anchors(r).a,.64);return true;
}
void World::release(Rig r){s.p.mechanisms[index(r)].held=false;}
void World::machinery(){
    for(size_t i=0;i<rigs;++i){
        Rig r=asRig(i);auto& m=s.p.mechanisms[i];
        if(rigRoom(r)!=s.room())continue;
        m.ring=std::max(0.,m.ring-tick);
        if(m.attempt<=0){m.travel=m.held?(s.safe(r)?.31:1.):0.;continue;}
        double was=.82-m.attempt;m.attempt=std::max(0.,m.attempt-tick);
        double time=.82-m.attempt;
        bool stopped=s.safe(r);
        double push=stopped?.31+.034*std::sin(time*39.)*std::exp(-2.*time):1.;
        m.travel=push*ramp(time,0,.31)*(m.held?1.:1.-ramp(time,.47,.82));
        if(was<.321&&time>=.321){
            if(stopped&&m.travel<firingLine(r)){
                ++m.stops;m.ring=.49;
                sound(Sound::Creak,anchors(r).a);sound(Sound::Brake,anchors(r).b);
                if(r==Rig::Cuff&&!s.p.free){s.p.free=true;sound(Sound::Warning,s.pos,.61);}
            }else {
                ++m.fires;sound(Sound::Knock,anchors(r).a);
                if(r==Rig::Cuff)fail(Cause::Caught,"Boing! Tie the lever back first.");
                if(r==Rig::Inlet){s.clock.flood=true;s.p.drained=false;}
                if(r==Rig::Blower&&!s.clock.danger)say("See it spin? Route the loop over the wheel.");
            }
            changed();
        }
    }
}
}
