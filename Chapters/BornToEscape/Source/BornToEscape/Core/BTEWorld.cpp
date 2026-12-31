#include "BTEWorld.h"
#include "BTEArchive.h"
#include "BTEEncounters.h"
namespace bte {
World::World(){objects.reserve(54);solids.reserve(60);sounds.reserve(24);collect();}
void World::sound(Sound cue,V pos,double level){
    if(cue==Sound::None)return;
    if(sounds.size()>=64)sounds.erase(sounds.begin(),sounds.begin()+16);
    sounds.push_back({cue,pos,level});
}
void World::contact(V p,Sound cue){
    s.pose.contact=p;s.pose.reach=.58;sound(cue,p);
    if(s.room()==Room::Chamber&&!s.p.free)s.yaw=0.;
    else if(s.hand.mode!=Work::Selected&&horizontal(s.pos,p)>.12)s.yaw=bearing(p-s.pos);
}
void World::say(const char* text,double seconds){s.message=text;s.messageAge=seconds;}
void World::begin(){
    // Exactly one entry path for skip and completion. Never auto-complete the first reach.
    s=Play{};s.movie=duration;rev=1;steps=0;misses.fill(0);sounds.clear();collect();
    say(firstGoal,4.);sound(Sound::Bell,s.pos,.42);
}
void World::advance(double seconds,Control control){
    if(!(seconds>0)||!std::isfinite(seconds)||s.paused||s.leaving())return;
    if(!control.walk.finite())control.walk={};
    // Retain accumulated substeps. Never skip simulation on a render hitch.
    remainder+=std::min(60.,seconds);
    while(remainder+1.e-9>=tick){
        remainder-=tick;
        if(s.intro()){
            s.movie+=tick;
            if(s.movie+1.e-8>=duration)begin();
        }else step(control);
        if(s.leaving()){remainder=0;break;}
    }
}
void World::step(Control input){
    if(s.room()==Room::Training&&s.lesson.direction){lessonTick();return;}
    s.messageAge=std::max(0.,s.messageAge-tick);
    if(s.recover>0){
        s.recover=std::max(0.,s.recover-tick);
        if(!s.recover)recover();
        return;
    }
    auto& c=s.clock;
    c.elapsed+=tick;s.hintAge+=tick;
    s.pose.reach=std::max(0.,s.pose.reach-tick);
    s.pose.settle=std::max(0.,s.pose.settle-tick);
    s.pose.wave=std::max(0.,s.pose.wave-tick);
    if(s.resting()){
        c.rest=std::max(0.,c.rest-tick);
        if(!s.resting()){s.pose={};sound(Sound::Chime,s.pos,.43);}
        return;
    }
    if(s.hand.mode==Work::Wound)s.hand.wound=clamp(s.hand.wound+tick/.43);
    if(s.hand.mode==Work::Drawing)s.hand.draw=clamp(s.hand.draw+tick/1.16);
    if(loaded(s.hand.mode)&&s.hand.rig==Rig::Giant){
        auto& sling=s.hand;
        if(sling.mode==Work::Loaded)sling.draw=clamp(sling.draw-tick/.43);
        sling.stepIn=clamp(sling.stepIn+tick/.47);
        auto seat=anchors(Rig::Giant).centre().flat()-X*(.377+1.632*sling.draw);
        s.pos=blend(sling.stepFrom,seat,ease(sling.stepIn));
        s.vel={};s.yaw=0.;
    }
    auto move=[](double& v,bool goal,double durationSec){v=clamp(v+(goal?1.:-1.)*tick/durationSec);};
    move(c.cart,s.p.cart,1.55);move(c.drawer,s.p.drawer,.42);move(c.door,open(),.58);
    move(c.cabinet,s.p.cabinet,.42);move(c.transfer,s.p.jig,.85);
    c.feed=std::max(0.,c.feed-tick);
    move(c.photoTurn,c.showSketch,.66);
    c.pageTurn=std::max(0.,c.pageTurn-tick/.84);
    if(s.onTape())c.tapeAt=std::min(tapeLength,c.tapeAt+tick);
    move(c.crowd,s.p.joined,1.12);
    move(c.stepAside,s.p.offer,.697);
    if(s.room()==Room::Pursuit&&s.p.cover&&s.pos.y>slatFront-.37&&c.shutter<1.){
        // A player can rush under the roller before the next tooth catches.
        s.p.cover=false;changed();sound(Sound::Latch,tallyWheel);
    }
    move(c.shutter,s.p.cover,.59);
    layout();
    motion(input);
    if(s.recover)return;
    ballistics();surveillance();machinery();
    if(!s.recover&&s.room()!=Room::Training)crossCheck();
    if(!s.recover&&s.room()==Room::Training)lessonTick();
    else if(!s.recover&&index(s.room())>=index(Room::Press))lateTick();
    if(!s.recover)checkExit();
    collect();
}
void World::collect(){
    objects.clear();layout();scene();
    if(s.room()==Room::Training)lessonObjects();
    else if(index(s.room())>=index(Room::Press))lateScene();
    for(size_t i=0;i<s.balls.size();++i){
        const auto& b=s.balls[i];
        if(b.resting)node({Kind::Pickup,int(i)},b.p,"Pick up ball",2.85);
    }
}
void World::enter(Room room){
    auto& p=s.p;
    // Behind each closed bulkhead the exit interlock is mechanical. Release
    // loops once. A room transition cannot manufacture extras or re-arm cameras.
    for(size_t i=0;i<rigs;++i)if(rigRoom(asRig(i))==p.room){
        auto& m=p.mechanisms[i];
        if(m.tied)p.spare=std::min(capacity,p.spare+1);
        m.caught=true;m.tied=m.guided=m.held=false;m.travel=m.attempt=m.ring=0;
    }
    for(auto& lens:p.eyes)lens.alarm=0;
    p.ammo=std::min(ammoMax,p.ammo+int(s.balls.size()));
    s.doorway=Play::Undecided;
    p.room=room;p.visits|=1u<<index(room);p.cart=false;p.locked=false;p.radio=false;
    p.drawer=p.cabinet=p.jig=false;p.tray=ammoMax;
    V boardFrom=s.pos-cityMoor;
    const auto running=s.clock.elapsed;
    const V approach=s.pos+origin(Room::Pursuit)-origin(Room::Bridge);
    const V stride=s.vel;const double heading=s.yaw;
    s.clock={};s.hand={};s.pose={};s.pos=spawn(room);s.vel={};s.yaw=0.;steps=0.;
    s.message.clear();s.messageAge=0;s.balls.clear();s.trouble=Cause::None;
    if(room==Room::Pursuit){
        // The launch and the roof use the same storm set. The trains, scouts,
        // rain and sweeping lights must not jump back to time zero at impact.
        s.clock.elapsed=running;s.pose.settle=.36;sound(Sound::Land,s.pos);
    }
    if(room==Room::Bridge){
        // Keep the player's actual lane. Cold starts still use the safe
        // checkpoint just inside the bridge.
        s.pos=approach;s.pos.z=0.;s.yaw=heading;s.vel=stride;
    }
    if(room==Room::Crossing){s.pose.motion=Motion::Seat;s.pose.start=s.pos=boardFrom;s.yaw=pi*.5;}
    changed();collect();sound(Sound::Bell,s.pos,.5);
}
void World::checkExit(){
    if(s.room()==Room::Chamber&&s.p.free){
        if(s.pos.x<10.88)s.doorway=Play::Undecided;
        if(s.doorway!=Play::Cleared){
            if(s.pose.motion==Motion::Ground&&std::abs(s.pos.y)<1.64&&
               (s.pos.x>gate-.64||(s.pos.x>11.52&&s.doorway==Play::Undecided))){
                // Also cover a jump or stretch which lands beyond the threshold.
                s.pos.x=std::min(s.pos.x,gate-.72);
                s.doorway=Play::Ask;s.vel={};cancel();sound(Sound::Bell,s.pos,.38);
            }
            return;
        }
    }
    if(index(s.room())<index(Room::Collector)&&s.clock.door>.97&&s.pos.x>gate+.32&&
       std::abs(s.pos.y)<1.46&&s.pose.motion==Motion::Ground)
        enter(Room(index(s.room())+1));
}
void World::fail(Cause reason,const char* message){
    if(s.recover)return;
    s.trouble=reason;s.recover=1.04;auto& count=misses[index(s.room())];
    if(count<65000)++count;
    s.hand={};say(message,4.);
    sound(Sound::Fail,s.pos);changed();
}
void World::recover(){
    if(s.room()==Room::Training){
        s.pos={};s.vel={};s.pose={};s.hand={};s.recover=0;s.trouble=Cause::None;
        s.p.spare=capacity;s.p.ammo=ammoMax;
        say("Back on the mat. Try again when you like.");collect();return;
    }
    auto msg=s.message;auto p=snapshot();resume(p);s.message=msg;s.messageAge=3.;
    sound(Sound::Bell,s.pos,.5);changed();
}
Snapshot World::snapshot()const{
    if(s.room()==Room::Training){
        World safe;
        safe.s.p=prior;safe.s.p.lessons=s.p.lessons;
        safe.s.movie=duration;safe.misses=misses;safe.rev=rev;
        return safe.snapshot();
    }
    Snapshot out{s.p,spawn(s.room()),misses,rev};
    auto& p=out.progress;
    if(p.home.rested&&s.room()==Room::Island)out.returnAt=p.home.respawn;
    if(p.cover&&s.room()==Room::Pursuit)out.returnAt=belowShop;
    if(p.joined&&s.room()==Room::Bridge)out.returnAt={14.25,0,0};
    p.ammo=std::min(ammoMax,p.ammo+int(s.balls.size()));
    for(auto& lens:p.eyes){lens.alarm=0;lens.spin=0;}
    for(size_t i=0;i<rigs;++i){
        auto& m=p.mechanisms[i];
        // A sustained test weight remains on a secured pair. Reset unsafe
        // pressure plates together with the trolley. No transient firing travel.
        m.ring=0;m.attempt=0;
        m.held=(p.room==Room::Press&&(asRig(i)==Rig::East||asRig(i)==Rig::West)
                &&p.cart&&protectedBy(p,Rig::East)&&protectedBy(p,Rig::West));
        m.travel=m.held&&!m.caught?.31:0.;
    }
    if(p.room==Room::Press&&!p.mechanisms[index(Rig::West)].held)p.cart=false;
    // Do not serialize a live attack. A jam with a half-tie is transient.
    // Once the knot has consumed a loop, retain the wrist at its socket and
    // replay any unfinished resistance stroke before uncovering the power plug.
    auto& boss=p.boss;
    boss.clock=0.;boss.net={};boss.target={};boss.tip={};
    if(p.room==Room::Collector&&boss.phase!=Boss::Down){
        auto& m=p.mechanisms[index(boss.stage?Rig::ClawR:Rig::ClawL)];
        boss.phase=!m.tied?Boss::Seek:(m.stops?Boss::Exposed:Boss::Snag);
    }
    return out;
}
bool World::resume(const Snapshot& record){
    if(!archive::valid(record))return false;
    const auto& p=record.progress;
    if(index(p.room)>=int(rooms)||!record.revision||!record.returnAt.finite()||
       p.spare<0||p.spare>capacity||p.ammo<0||p.ammo>ammoMax)return false;
    s=Play{};s.p=p;s.pos=record.returnAt;s.movie=duration;rev=record.revision;
    misses=record.setbacks;
    s.clock.cabinet=p.cabinet?1.:0.;s.clock.transfer=p.jig?1.:0.;
    s.clock.drawer=p.drawer?1.:0.;s.clock.cart=p.cart?1.:0.;s.clock.crowd=p.joined?1.:0.;
    s.clock.door=open()?1.:0.;s.clock.shutter=p.cover?1.:0.;
    if(p.room==Room::Bridge&&p.offer){s.clock.wave=16.;s.clock.stepAside=1.;}
    if(p.room==Room::Crossing){s.pose.motion=Motion::Seat;s.pose.start=s.pos=firstStep;s.yaw=pi*.5;}
    if(p.room==Room::Collector&&(p.boss.phase==Boss::Snag||p.boss.phase==Boss::Exposed))
        s.p.boss.tip=anchors(p.boss.stage?Rig::ClawR:Rig::ClawL).a;
    sounds.clear();collect();steps=0.;
    return true;
}
void World::cancel(){
    if(s.hand.mode==Work::Free&&!s.awningPreview)return;
    s.hand={};s.movingChest=s.awningPreview=false;collect();sound(Sound::Unwind,s.pos,.6);
    say("Relaxed. Your supplies are safe.",1.4);
}
bool World::act(Action a){
    if(a.type==Action::Pause){s.paused=!s.paused;return true;}
    if(s.paused)return false;
    if(s.intro()){if(a.type!=Action::Skip)return false;begin();return true;}
    if(s.resting()){
        if(a.type!=Action::Skip)return false;
        s.clock.rest=0.;s.pose={};s.messageAge=0;return true;
    }
    if(!s.active())return false;
    if(s.room()==Room::Crossing){
        if(a.type!=Action::Skip)return false;
        enter(Room::Island);return true;
    }
    if(s.leaving()){
        if(a.type!=Action::Stay&&a.type!=Action::Continue)return false;
        s.doorway=a.type==Action::Stay?Play::Stayed:Play::Cleared;
        if(s.doorway==Play::Stayed)say("The practice lift is back by the glass chamber.",3.);
        else say("Walk through the door to the workshop.",2.);
        s.hintAge=0.;return true;
    }
    if(a.type==Action::Stay||a.type==Action::Continue)return false;
    if(a.type==Action::LeaveTraining)return s.room()==Room::Training&&training();
    if(a.type==Action::Restart){s.message="Back at the safe spot.";recover();return true;}
    if(a.type==Action::Cancel){cancel();return true;}
    if(a.type==Action::Jump){
        if(s.pose.motion!=Motion::Ground||s.hand.mode!=Work::Free||(s.room()==Room::Chamber&&!s.p.free))
            return false;
        s.pose.start=s.pos;s.vel.z=5.9;s.pose.motion=Motion::Air;sound(Sound::Whoosh,s.pos);return true;
    }
    if(a.type==Action::Select){
        if(s.awningPreview)return reject("Finish the roof or cancel the preview.");
        if(s.hand.mode!=Work::Free)return reject("Finish this move or cancel first.");
        if(!s.p.spare)return reject("No spare loops. Look for the striped reel.");
        s.hand.mode=Work::Selected;contact(s.pos+Z*1.08-Y*.29,Sound::Unwind);
        say("Pick the first hook.");return true;
    }
    if(a.type==Action::Draw)return draw();
    if(a.type==Action::Loose)return fire();
    if(a.type==Action::Assist)return assist();
    if(a.type==Action::Rotate&&s.hand.mode==Work::Placing){
        s.angle=std::remainder(s.angle+pi*.5,2*pi);sound(Sound::Click,s.pos);return true;
    }
    if(a.type==Action::Skip||a.type==Action::Rotate)return false;
    if(s.pose.motion!=Motion::Ground&&a.key.kind!=Kind::Ladder)
        return reject("Land before using that.");
    const Node* target=get(a.key);
    if(!target)return reject("Look for a marked point.");
    if(!reachable(*target))return reject(visible(*target)?"A little closer.":"Something is in the way.");
    Node n=*target;
    if(a.type==Action::Grapple&&n.key.kind!=Kind::Hook)return false;
    bool ok=a.type==Action::Untie?unbind(n):interact(n);
    if(ok){s.hintAge=0;collect();}
    return ok;
}
const Node* World::get(Key k)const{for(const auto& n:objects)if(n.key==k)return &n;return nullptr;}
bool World::clearLine(V a,V b,bool hand)const{
    for(const auto& item:solids){
        if(!(hand?item.hand:item.shot))continue;
        auto h=slab(a,b,item.box);
        if(h&&h.t<.992)return false;
    }
    return true;
}
bool World::visible(const Node& n)const{
    V a=s.pos+Z*1.24,b=n.p;
    // Contacts sit on a surface. The last few centimetres belong to the prop.
    return clearLine(a,b-(b-a).unit()*.045,true);
}
bool World::reachable(const Node& n)const{
    return distance(s.pos+Z*1.22,n.p)<=n.reach&&visible(n);
}
Key World::focus(V eye,V forward,bool guided)const{
    Key k{};double best=-2.;
    if(!s.active())return {};
    Key suggested=guided?hint().key:Key{};
    for(const auto& n:objects){
        if(!reachable(n))continue;
        V delta=n.p-eye;
        double dot=delta.unit().dot(forward);
        if(dot<.34&&suggested!=n.key)continue;
        double score=2.*dot-.035*delta.len()+(suggested==n.key?.95:0.);
        if(score>best){k=n.key;best=score;}
    }
    return k;
}
V World::cameraSafe(V from,V wanted)const{
    double t=1.;
    // A walkable surface is still a camera occluder. Do not pull a boom
    // through a deck when aiming high, even after rotation or smoothing.
    const double plane=support(from)+.195;
    if(from.z>=plane&&wanted.z<plane)wanted.z=plane;
    for(const auto& o:solids)if(o.body||o.type==Mount::View||o.type==Mount::Deck){
        auto h=slab(from,wanted,o.box.grow(.095));
        if(h)t=std::min(t,std::max(.0,h.t-.04));
    }
    return blend(from,wanted,t);
}
}
