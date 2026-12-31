#include "BTEWorld.h"
namespace bte {
bool World::load(const Node& n){
    Rig r=n.rig();auto& h=s.hand;
    if(!sling(r)||!tied(s.p,r))return false;
    if(h.rig==r&&h.mode==Work::Loaded)return draw();
    if(h.rig==r&&h.mode==Work::Drawing)return fire();
    if(h.mode!=Work::Free)return reject("Put down your other loop.");
    if(r!=Rig::Giant&&!s.p.ammo)return reject("Take a ball from the drawer.");
    if(r!=Rig::Giant&&s.down(anchors(r).camera))return reject("The lens has folded away.");
    if(s.pos.x>=n.p.x-.25||std::abs(s.pos.y-n.p.y)>1.3)return reject("Stand behind the middle of the loop.");
    h.rig=r;h.mode=Work::Loaded;h.draw=0.;h.yaw=0.;h.pitch=19.*deg;
    if(r==Rig::Giant){
        h.stepFrom=s.pos;h.stepIn=0.;h.pitch=0.;
        say("Hold the sling. Let go when the path clears.",3.18);
    }
    contact(n.p,Sound::Latch);return true;
}
V World::launchSpot()const{
    if(!loaded(s.hand.mode))return s.pos+Z;
    return anchors(s.hand.rig).centre()+Z*.055;
}
V World::pullPoint()const{
    // On the big sling the actor is the payload. Its loop bears the
    // shoulder blades while the two palms take the bridle handles.
    if(s.hand.rig==Rig::Giant){
        V seat=s.pos-X*.197+Z*(1.16-s.hand.draw*.162);
        return blend(launchSpot(),seat,ramp(s.hand.stepIn,.15,.89));
    }
    V v=aim(s.hand.yaw,s.hand.pitch)*(.14+s.hand.draw*1.01);
    v.z=clamp(v.z,-.36,.215);
    return launchSpot()-v;
}
bool World::draw(){
    auto& h=s.hand;
    if(h.mode!=Work::Loaded)return reject("Load the middle of the sling first.");
    h.mode=Work::Drawing;if(h.rig!=Rig::Giant)h.draw=0;sound(Sound::Pull,pullPoint());return true;
}
void World::aimBy(double yaw,double pitch){
    auto& h=s.hand;
    if(!loaded(h.mode)||h.rig==Rig::Giant||!s.active()||!std::isfinite(yaw)||!std::isfinite(pitch))return;
    h.yaw=clamp(h.yaw+yaw,-1.05,1.05);h.pitch=clamp(h.pitch+pitch,-.29,1.21);
}
void World::setAim(V p){
    V d=p-launchSpot();
    if(d.len2()<1.e-9||!d.finite())return;
    aimBy(bearing(d)-s.hand.yaw,slope(d)-s.hand.pitch);
}
V World::launchVelocity()const{
    // Energy in a prestretched pair of rubber strands. A heavier loaded
    // sling has a separate roof flight, never a faster ball mode.
    double pull=.14+s.hand.draw*1.01;
    double speed=std::sqrt(10.2+190.*pull*pull+52.*pull);
    return aim(s.hand.yaw,s.hand.pitch)*speed;
}
bool World::assist(){
    auto& h=s.hand;
    if(!s.active()||!options.assist||h.mode!=Work::Drawing||h.rig==Rig::Giant)return false;
    const V d=cameraSpot(anchors(h.rig).camera)-launchSpot();
    double v2=launchVelocity().len2(),x=d.flat().len(),disc=v2*v2-g*(g*x*x+2*d.z*v2);
    if(disc<0)return reject("Pull a little farther.");
    double angle=std::atan2(v2-std::sqrt(disc),g*x);
    double oldPitch=h.pitch,oldYaw=h.yaw;
    h.pitch=angle;h.yaw=bearing(d);
    if(!shot(false).allowed){
        h.pitch=std::atan2(v2+std::sqrt(disc),g*x);
        if(h.pitch>1.21||!shot(false).allowed){
            h.yaw=oldYaw;h.pitch=oldPitch;
            return reject("An obstacle blocks that shot. Try a different pull.");
        }
    }
    sound(Sound::Chime,launchSpot(),.62);return true;
}
Contact World::trace(V a,V b)const{
    Contact first;
    for(const auto& o:solids){
        if(!o.shot)continue;
        auto h=slab(a,b,o.box.grow(ballR));
        if(h&&h.t<first.hit.t){first.hit=h;first.type=o.type;}
    }
    const auto c=localCamera(s.room());
    if(c!=Camera::None&&!s.down(c)){
        auto h=sphere(a,b,cameraSpot(c),.32+ballR);
        if(h&&h.t<first.hit.t){first.hit=h;first.camera=c;}
    }
    if(first.hit)first.centre=blend(a,b,first.hit.t);
    return first;
}
Curve World::shot(bool marks)const{
    Curve c;
    if(!loaded(s.hand.mode)||s.hand.rig==Rig::Giant)return c;
    V p=launchSpot(),v=launchVelocity();c.v=v;
    if(marks){c.marks.reserve(58);c.marks.push_back(p);}
    for(int i=1;i<=480;++i){
        V next=parabola(p,v,tick);auto result=trace(p,next);
        if(result.hit){
            c.first=result;c.time=(i-1+result.hit.t)*tick;
            c.allowed=result.camera!=Camera::None&&result.camera==anchors(s.hand.rig).camera;
            if(marks)c.marks.push_back(result.centre);
            break;
        }
        p=next;v.z-=g*tick;
        if(marks&&i%6==0)c.marks.push_back(p);
    }
    return c;
}
Curve World::preview()const{
    if(s.hand.rig!=Rig::Giant)return shot(true);
    Curve arc;
    V dest=origin(Room::Pursuit)-origin(Room::Collector)+spawn(Room::Pursuit);
    arc.allowed=s.hand.draw>=.74;
    // Elastic work adds loft. At 74% the shoes and head clear both
    // open sashes. Discharge cannot push sideways into either support.
    double t=2.37+.15*ramp(s.hand.draw,.74,1.);V v=toPoint(s.pos,dest,t);arc.v=v;arc.time=t;
    for(int i=0;i<=48;++i)arc.marks.push_back(parabola(s.pos,v,t*i/48.));
    arc.first.centre=dest;return arc;
}
bool World::fire(){
    auto h=s.hand;
    if(h.mode!=Work::Drawing)return false;
    const auto* centre=get({Kind::Sling,h.rig});
    if(!centre||!reachable(*centre)||!tied(s.p,h.rig)){cancel();return false;}
    if(h.rig==Rig::Giant){
        auto arc=preview();
        if(!arc.allowed){s.hand.mode=Work::Loaded;return reject("Pull farther to clear the skylight.");}
        V sling=pullPoint();
        s.p.mechanisms[index(Rig::Giant)].ring=.56;
        s.hand={};advanceArc(arc.v,arc.first.centre,arc.time,Motion::Giant,sling);
        sound(Sound::Snap,sling,.93);
        sound(Sound::Fling,s.pos);return true;
    }
    if(!s.p.ammo)return reject("Refill the ball drawer.");
    const V start=launchSpot(),velocity=launchVelocity();
    if(s.balls.size()>=18)s.balls.erase(s.balls.begin());
    s.balls.push_back({start,velocity});--s.p.ammo;
    s.p.mechanisms[index(h.rig)].ring=.59;s.hand={};
    contact(start,Sound::Fling);changed();return true;
}
void World::cutAlarm(Camera c){
    auto& w=s.p.eyes[index(c)];if(w.dead)return;
    w.dead=true;w.alarm=0.;w.spin=1.55;
    sound(Sound::Snap,cameraSpot(c));sound(Sound::Crackle,cameraSpot(c),.82);
    if(c==Camera::Target)teach(Lesson::Launch);
    say("Camera off. The way is clear!",2.3);changed();
}
void World::ballistics(){
    for(auto& b:s.balls){
        if(b.resting)continue;
        b.age+=tick;
        V end=parabola(b.p,b.v,tick);
        auto c=trace(b.p,end);
        if(!c.hit){b.p=end;b.v.z-=g*tick;}
        else {
            b.p=c.centre+c.hit.n*.002;b.v.z-=g*tick*c.hit.t;
            if(c.camera!=Camera::None)cutAlarm(c.camera);
            double speed=b.v.len();
            if(speed>2.05)sound(Sound::Bounce,b.p,clamp(speed/13.,.17,.85));
            b.v=(b.v-c.hit.n*(1.63*b.v.dot(c.hit.n)))*.76;
            if(c.hit.n.z>.6&&(std::abs(b.v.z)<.31||b.age>6.)){
                b.resting=true;b.v={};
            }
        }
        if(b.age>8.||b.p.z<-6.){
            // A ball wedged between moving objects rolls to the local return lip.
            b.p=anchors(s.room()==Room::Bridge?Rig::Rail:s.room()==Room::Flood?Rig::Truck:Rig::Bench).centre();
            b.p+=V{-1.87,-1.03,ballR-.002-b.p.z};
            b.v={};b.resting=true;
        }
    }
}
Sight World::scan()const{
    auto c=localCamera(s.room());
    if(c==Camera::None||c==Camera::Target||s.down(c))return {};
    V originPt=cameraSpot(c);
    double y=scanSpeed(s.clock.elapsed);
    V lookout{6.6,2.95*y,1.11};
    if(c==Camera::Tracker)lookout={6,1.7*y,1.12};
    return {originPt,(lookout-originPt).unit(),c==Camera::Tracker?5.81:7.91,.41,true};
}
void World::surveillance(){
    Camera c=localCamera(s.room());if(c==Camera::None)return;
    auto& w=s.p.eyes[index(c)];w.spin=std::max(0.,w.spin-tick);
    Sight f=scan();if(!f.active)return;
    V target=s.pos+Z*1.07,d=target-f.start;
    bool seen=d.len()<f.reach&&f.dir.dot(d.unit())>std::cos(f.angle)&&clearLine(f.start,target);
    if(seen&&w.alarm==0)sound(Sound::Warning,f.start,.55);
    w.alarm=clamp(w.alarm+(seen?tick/1.48:-tick/.36));
    if(w.alarm>=1.){
        ++w.sightings;fail(Cause::Sighting,"Spotted. Aim a ball at the glowing camera.");
    }
}
}
