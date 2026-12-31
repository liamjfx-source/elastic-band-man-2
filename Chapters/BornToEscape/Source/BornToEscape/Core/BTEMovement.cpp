#include "BTEEncounters.h"
namespace bte {
Limits World::area()const{
    switch(s.room()){
    case Room::Training:return {-1.9,25.1,-10.8,10.8};
    case Room::Pursuit:return {-1.8,45.1,-8.9,8.9};
    case Room::Bridge:return {-1.8,26.,-5.2,5.2};
    case Room::Crossing:return {-2.3,2.3,-.88,.88};
    case Room::Island:return {-.9,39.,-16.,16.};
    case Room::Collector:return {-1.6,14.7,-4.8,4.8};
    default:return {-1.6,14.75,-4.8,4.8};
    }
}
void World::layout(){
    solids.clear();Room r=s.room();auto a=area();
    if(index(r)<index(Room::Collector)){
        obstacle({6.5,-5.,3.},{19,.4,6},Mount::Solid);
        obstacle({6.5,5.,3.},{19,.4,6},Mount::Solid);
        obstacle({-1.8,0,3.},{.4,10,6},Mount::Solid);
        obstacle({6.5,0,6.55},{19,10,.22},Mount::Trim);
        for(double j:{-1.,1.})obstacle({gate,j*3.21,2.92},{.42,3.44,6});
        obstacle({gate,0,4.89},{.42,3.,3.24});
        if(s.clock.door<.99)obstacle({gate,0,1.65+3.4*ease(s.clock.door)},{.28,3.06,3.3},Mount::Latch);
    }
    if(r==Room::Collector){
        for(double side:{-1.,1.})obstacle({6.5,5.*side,3.},{19,.4,6});
        obstacle({-1.8,0,3.},{.4,10,6});
    }
    if(r==Room::Chamber){
        if(s.p.free){
            cameraBox({2.38,-.405,1.384},{.57,1.284,.856});
            for(double k:{-1.,1.}){
                cameraBox({-1.215,1.075*k,1.71},{.12,.12,3.42});
                cameraBox({.935,1.075*k,1.71},{.12,.12,3.42});
                cameraBox({-.14,1.52*k,1.71},{.12,.12,3.42});
            }
        }
        obstacle({2.035,0,.46},{.98,3.39,.92},Mount::Furniture);
        for(double k:{-1.,1.}){
            obstacle({8.25,3.83*k,1.59},{1.85,1.8,3.18},Mount::Furniture);
            obstacle({11.95,3.63*k,.818},{.576,1.027,1.636},Mount::Furniture);
        }
        obstacle({3.07,1.92,.51},{.121,.121,1.02},Mount::Furniture,true,true,false);
        if(!s.p.free||s.clock.door<.9){
            // Slot is open at the height of the release lever and reel.
            for(double side:{-1.,1.})obstacle({-.13,side*1.38,1.6},{2.78,.08,3.24},Mount::View);
            obstacle({1.16,0,.348},{.08,2.76,.696},Mount::View);
            obstacle({1.16,0,2.57},{.08,2.76,1.49},Mount::View);
            obstacle({1.16,0,1.12},{.05,2.76,.86},Mount::View,true,false,false);
        }
    }
    if(r==Room::Workshop){
        obstacle({3.83,0,.48},{1.42,3.54,.96},Mount::Furniture);
        if(s.p.drawer&&s.clock.drawer<1.)obstacle({2.875,-.53,.588},{.48,1.02,.18},Mount::Dynamic,true,false,false);
        if(s.p.cabinet&&s.clock.cabinet<1.)obstacle({2.875,.62,.588},{.48,1.02,.18},Mount::Dynamic,true,false,false);
        if(s.clock.drawer>.04)obstacle({3.1-.225*ease(s.clock.drawer),-.53,.588},
            {.48*ease(s.clock.drawer),1.02,.18},Mount::Dynamic,true,true,false);
        if(s.clock.cabinet>.04)obstacle({3.1-.225*ease(s.clock.cabinet),.62,.588},
            {.48*ease(s.clock.cabinet),1.02,.18},Mount::Dynamic,true,true,false);
        V tool=repairCart(s.clock.cart);
        obstacle(tool+Z*.435,{1.07,.8,.87},Mount::Dynamic);
        if(s.clock.cart>.001&&s.clock.cart<.999){
            // Reserve only the unswept part of the rail while the trolley rolls.
            V last=repairCart(s.p.cart?1.:0.);
            obstacle((tool+last)*.5+Z*.434,{std::abs(last.x-tool.x)+1.07,.8,.868},
                Mount::Dynamic,true,false,false);
        }
        obstacle({8.35,3.91,1.17},{.56,1.5,2.35},Mount::Furniture);
        obstacle({8.96,-3.695,.937},{.56,1.963,1.875},Mount::Furniture);
        obstacle({4.98,-4.3,1.05},{3.125,.83,2.1},Mount::Furniture);
        obstacle({4.197,1.197,1.14},{.427,.256,.34},Mount::Furniture);
        obstacle({3.74,1.56,1.13},{.24,.343,.306},Mount::Furniture,true,true,false);
    }
    if(r==Room::Training)lessonLayout();
    else if(index(r)>=index(Room::Press))lateLayout();
    if(r!=Room::Pursuit&&r!=Room::Current&&r!=Room::Lift&&r!=Room::Fan&&r!=Room::Island)
        obstacle({(a.minX+a.maxX)/2,0,-.21},{a.maxX-a.minX+1.,2*a.maxY+.4,.42},Mount::Deck,false,true,false);
}
double World::floor(V at)const{
    double f=s.room()==Room::Training?0.:support(at);
    if(s.room()==Room::Training){
        if(at.x>3.95&&at.x<5.82&&std::abs(at.y)<1.42)f=.41;
        if(horizontal(at,practicePad)<1.26)f=.50;
    }
    for(auto& o:solids){
        if(!o.body||o.type!=Mount::Furniture)continue;
        const auto& b=o.box;
        if(at.x>b.low.x-.04&&at.x<b.high.x+.04&&at.y>b.low.y-.04&&at.y<b.high.y+.04&&at.z>b.high.z-.09)
            f=std::max(f,b.high.z);
    }
    return f;
}
bool World::wayClear(V at)const{
    if(!at.finite())return false;
    Limits a=area();
    if(at.x<a.minX+playerRadius||at.x>a.maxX-playerRadius||at.y<a.minY+playerRadius||at.y>a.maxY-playerRadius)return false;
    for(const auto& item:solids){
        if(!item.body)continue;
        Box b=item.box;
        if(at.z>=b.high.z-.01||at.z+playerHeight<=b.low.z+.01)continue;
        double x=at.x-clamp(at.x,b.low.x,b.high.x),y=at.y-clamp(at.y,b.low.y,b.high.y);
        if(x*x+y*y<playerRadius*playerRadius)return false;
    }
    return true;
}
void World::motion(Control in){
    auto& h=s.hand;
    auto mode=s.pose.motion;
    if(mode==Motion::Seat||s.resting())return;
    if(mode!=Motion::Ground&&mode!=Motion::Air){flight();return;}
    auto d=in.walk.flat();if(d.len2()>1.)d=d.unit();
    if(loaded(h.mode)||(s.room()==Room::Chamber&&!s.p.free))d={};
    double speed=in.run?5.45:3.28;
    if(h.mode==Work::Placing)speed=2.18;
    double desired=speed*(s.room()==Room::Flood&&s.clock.water>.48?.61:1.);
    double stepScale=mode==Motion::Ground?1.:.52;
    s.vel.x=blend(s.vel.x,d.x*desired,stepScale);
    s.vel.y=blend(s.vel.y,d.y*desired,stepScale);
    if(d.len2()>.03)s.yaw=bearing(d);
    V last=s.pos;
    for(V shift:{X*(tick*s.vel.x),Y*(tick*s.vel.y)}){
        V next=s.pos+shift;
        double floorAt=floor(next);
        if(mode==Motion::Ground&&floorAt>s.pos.z+.29)continue;
        if(mode==Motion::Ground&&floorAt>=s.pos.z-.29)next.z=floorAt;
        if(wayClear(next))s.pos=next;
    }
    if(s.hand.mode==Work::Draping||s.hand.mode==Work::Wound){
        Pair pair=anchors(s.hand.rig);V fixed=h.reverse?pair.b:pair.a;
        if(h.guided)fixed=pair.guide;
        if(distance(fixed,s.pos+Z*1.19)>std::max(3.34,pair.relaxed*2.03)||!clearLine(fixed,s.pos+Z*1.19,true)){
            cancel();say("Too far. Your loop came back.");
        }
    }
    double ground=floor(s.pos);
    if(mode==Motion::Ground&&s.pos.z-ground>.3){s.pose.start=last;s.vel.z=0;s.pose.motion=Motion::Air;}
    if(s.pose.motion==Motion::Air){
        double after=s.pos.z+s.vel.z*tick-.5*g*tick*tick;
        s.vel.z-=g*tick;
        if(s.vel.z<=0&&after<=ground&&s.pos.z>=ground-.08){
            if(passedGap(s.pose.start.x,s.pos.x)){
                fail(Cause::Shaft,"Try the overhead grip to get across safely.");return;
            }
            s.pos.z=ground;s.pose.motion=Motion::Ground;s.pose.settle=.28;s.vel.z=0;
            sound(Sound::Land,s.pos,.55);
        }else if(wayClear({s.pos.x,s.pos.y,after}))s.pos.z=after;
        else if(s.vel.z>0)s.vel.z=0;
        else {s.pos=last;s.vel.z=0;}
    }else{
        steps+=horizontal(s.pos,last);
        if(steps>.94){steps=0;sound(Sound::Step,s.pos,.43);}
    }
    if(h.mode==Work::Placing)s.placement=candidate();
    if(s.pos.z < -16.)fail(Cause::Water,"Let's try that crossing again.");
}
bool World::passedGap(double before,double after)const{
    // Each required swing or beam has its own take-off ledge. A plain jump can
    // still land on the same ledge. Never trap the player on the wrong side.
    const auto crossed=[=](double x){return std::min(before,after)<x&&std::max(before,after)>=x;};
    switch(s.room()){
    case Room::Fan:return crossed(8.);
    case Room::Current:return crossed(4.6)||crossed(9.);
    case Room::Lift:return crossed(4.78)||crossed(9.26);
    case Room::Bridge:return crossed(6.17)||crossed(10.89);
    default:return false;
    }
}
bool World::landingSafe(V target)const{
    if(!wayClear(target)||passedGap(s.pos.x,target.x))return false;
    switch(s.room()){
    case Room::Fan:case Room::Current:case Room::Bridge:case Room::Lift:
        if(target.z<-.29)return false;
        break;
    case Room::Island:
        if(!ashore(target)||target.z<-.01)return false;
        break;
    case Room::Pursuit:
        if(target.z<-9.1&&std::abs(target.y)>8.63)return false;
        break;
    case Room::Laser:
        if(target.x>4.26&&!s.safe(Rig::Laser))return false;
        break;
    case Room::Press:
        if(target.x>5.49&&(!s.safe(Rig::West)||!s.safe(Rig::East)))return false;
        break;
    case Room::Furnace:
        if(target.x>4.72&&(!s.safe(Rig::Belt)||!s.safe(Rig::Burner)))return false;
        break;
    default:break;
    }
    // Reject a sharply dropping rim even when its centre point has support.
    for(V edge:{X,-X,Y,-Y}){
        auto at=target+edge*(.84*playerRadius);
        if(floor(at)<target.z-.307)return false;
    }
    return true;
}
bool World::ballisticSafe(const stretch::Arc& arc)const{
    if(!arc.Valid())return false;
    for(int k=1;k<=arc.segments;++k){
        V at=metres(arc.At(arc.seconds*k/arc.segments));
        if(!wayClear(at)||floor(at)>at.z+.04)return false;
    }
    return true;
}
Curve World::travel(V target,double power)const{
    Curve path;
    if(!s.active()||!idle(s)||!target.finite()||!std::isfinite(power)||
       (s.room()==Room::Chamber&&!s.p.free)||s.room()==Room::Crossing)return path;
    double surface=floor(target);
    if(surface<-14.||std::abs(surface-target.z)>.35)return path;
    target.z=surface;
    if(!landingSafe(target))return path;
    auto selected=stretch::Choose(cm(s.pos),cm(target),1,power,g*100.,
        [&](const stretch::Arc& a){return ballisticSafe(a);});
    const auto& arc=selected.arc;if(!arc.Valid())return path;
    path.time=arc.seconds;path.v=metres(arc.velocity);path.first.centre=target;
    path.allowed=selected.result==stretch::Result::Ready;
    for(int i=0;i<=32;++i)path.marks.push_back(metres(arc.At(arc.seconds*i/32.)));
    return path;
}
bool World::stretchTo(V target,double power){
    auto path=travel(target,power);
    if(!path.allowed)return reject("Pick a clear landing closer to you.");
    advanceArc(path.v,path.first.centre,path.time,Motion::Stretch);return true;
}
void World::advanceArc(V v,V end,double time,Motion motionType,V hook){
    auto& m=s.pose;m.start=s.pos;m.landing=end;m.motion=motionType;
    m.duration=time;m.elapsed=0;m.anchor=hook;m.reach=0;
    s.vel=v;s.yaw=bearing(end-s.pos);sound(Sound::Whoosh,s.pos,.64);
}
V World::arcPoint(double elapsed)const{
    auto& m=s.pose;double u=clamp(elapsed/m.duration);
    if(m.motion==Motion::Swing){
        V p=blend(m.start,m.landing,ease(u));
        // Angular sweep around the actual grip. Slight radial give at the nadir.
        V l=m.start-m.anchor,r=m.landing-m.anchor;
        V dir=blend(l.unit(),r.unit(),u).unit();
        V orbit=m.anchor+dir*(blend(l.len(),r.len(),u)+.09*std::sin(u*pi));
        // Pull the elastic shorter over a roof lip, with the grip kept above the wrist.
        double tuck=s.room()==Room::Pursuit?1.63:.32;
        return blend(p,orbit,.62)+Z*(tuck*std::sin(u*pi));
    }
    if(m.motion==Motion::Roll||m.motion==Motion::Squeeze)return blend(m.start,m.landing,ease(u));
    if(m.motion==Motion::Scramble){
        // Rise on the street side before bringing either shoe across the coping.
        V top=m.anchor-X*.464+Z*.241;
        if(u<.59)return blend(m.start,top,ease(u/.59));
        return blend(top,m.landing,ease((u-.59)/.41))+Z*(.283*peak(u-.59,.41));
    }
    if(m.motion==Motion::Rise)
        return blend(m.start,m.landing,ease(u))+Z*(1.22*std::sin(pi*u));
    return parabola(m.start,s.vel,elapsed);
}
void World::flight(){
    auto& m=s.pose;m.elapsed=std::min(m.duration,m.elapsed+tick);
    V next=arcPoint(m.elapsed);
    if(m.motion!=Motion::Giant&&(!wayClear(next)||(s.room()!=Room::Training&&!swingFree(next)))){
        s.vel={};m.start=s.pos;m.motion=Motion::Air;say("That way is blocked.");return;
    }
    s.pos=next;
    if(m.elapsed+1.e-8>=m.duration){
        if(m.motion==Motion::Giant){enter(Room::Pursuit);return;}
        if(m.motion==Motion::Swing||m.motion==Motion::Rise){
            if(s.room()==Room::Current||s.room()==Room::Bridge||s.room()==Room::Lift)
                s.clock.hop=m.landing.x>9.5?2:1;
            if(s.room()==Room::Fan)s.clock.hop=1;
        }
        if(s.room()==Room::Training){
            if(m.motion==Motion::Swing)teach(Lesson::Swing);
            if(m.motion==Motion::Bounce)teach(Lesson::Rebound);
            if(m.motion==Motion::Roll)teach(Lesson::Roll);
            if(m.motion==Motion::Squeeze)teach(Lesson::Squeeze);
            if(m.motion==Motion::Stretch&&horizontal(m.landing,practicePad)<1.13)teach(Lesson::Stretch);
        }
        s.pos=m.landing;s.vel={};m.motion=Motion::Ground;m.settle=.36;
        sound(Sound::Land,s.pos);changed();
    }
}
}
