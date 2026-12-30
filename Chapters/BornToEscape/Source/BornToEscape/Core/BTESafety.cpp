#include "BTEEncounters.h"
namespace bte {
bool World::lateOpen()const{
    switch(s.room()){
    case Room::Press:return s.mech(Rig::West).caught&&s.mech(Rig::East).caught;
    case Room::Laser:return s.safe(Rig::Laser)&&s.clock.hop>=1;
    case Room::Fan:return s.safe(Rig::Blower)&&s.clock.hop>=1;
    case Room::Flood:return s.p.opened&&s.safe(Rig::Inlet)&&s.down(Camera::Coolant)&&!s.clock.flood;
    case Room::Current:return s.safe(Rig::Platform)&&s.clock.hop>=2;
    case Room::Furnace:return s.safe(Rig::Belt)&&s.safe(Rig::Burner)&&s.clock.hop>=1;
    case Room::Lift:return s.safe(Rig::Catch)&&s.clock.hop>=2;
    case Room::Archive:return s.p.archive;
    default:return false;
    }
}
bool World::lateAction(const Node& n){
    using K=Kind;
    auto& p=s.p;auto& t=s.clock;
    Sound fx=Sound::Latch;
    if(s.hand.mode==Work::Placing&&n.key.kind!=K::Place)return reject("Place it or cancel the preview.");
    switch(n.key.kind){
    case K::Hook:case K::Ladder:return hang(n);
    case K::Trolley:
        if((t.cart>.001&&t.cart<.999)||s.pos.x>truck(1.).x+1.29)return reject("Take the rear handle once the wheels stop.");
        if(p.room==Room::Flood&&(tied(p,Rig::Truck)||p.locked))return reject("Free the sling and release the brake.");
        if(p.room==Room::Press&&!p.cart&&s.pos.x>2.23&&std::abs(s.pos.y-.1)<.764)
            return reject("Stand beside the trolley or behind it.");
        if(p.room==Room::Flood&&!p.cart&&pointLine(truck(0.),truck(1.),s.pos)<1.)
            return reject("Stand clear of the painted trolley path.");
        p.cart=!p.cart;fx=Sound::Slide;break;
    case K::Switch:{
        auto r=p.room==Room::Laser?Rig::Laser:Rig::Blower;
        if(!lever(r))return reject("Give it a moment to settle.");
        say(s.safe(r)?"The brake held!":"Test only. Watch how the linkage moves.",2.4);break;}
    case K::Lock:
        if(tied(p,Rig::Truck))return reject("Untie both trolley handles first.");
        p.locked=!p.locked;fx=Sound::Brake;break;
    case K::Photograph:
        p.photo=true;t.showSketch=!t.showSketch;fx=Sound::Page;
        say(t.showSketch?"A bridge and three lights! She wants you to get out. Read it again in Pause.":
            "The technician. She waved at you through the glass.",6.7);break;
    case K::Hatch:
        if(t.flood)return reject("Use the floating crates to reach the drain.");
        if(!s.down(Camera::Coolant))return reject("The camera still has the hatch locked.");
        if(!lever(Rig::Inlet))return false;
        p.opened=s.safe(Rig::Inlet);fx=Sound::Hydraulic;break;
    case K::Drain:
        t.flood=false;p.drained=true;p.opened=false;p.spare=std::max(p.spare,1);
        say("Drained. There's a fresh loop for the valve.",3.);fx=Sound::Whirr;break;
    case K::Crate:{
        if(t.water<.52)return reject("Wait for a crate to float up.");
        V end=crates(n.key.item,t.water)+Z*.29;
        advanceArc({},end,.73,Motion::Rise,n.p);return true;}
    case K::BeltDoor:
        if(!s.safe(Rig::Burner)||!s.safe(Rig::Belt))return reject("Make the belt and furnace safe first.");
        t.hop=1;fx=Sound::Slide;break;
    case K::Brake:
        if(t.falling||t.hop)return false;
        t.falling=true;fx=Sound::Hydraulic;
        say(p.fuse?"Backup fuse connected. Reach for the beam.":"Reach up to the first beam.");break;
    case K::File:
        p.archive=true;t.pageTurn=1.;
        say("Voss wanted to reset your memory. She said no. Read Experiment 001 again in Pause.",8.8);
        fx=Sound::Page;break;
    case K::Prototype:
        p.prototype=true;fx=Sound::Creak;say("The prototype pulls tight, then springs back to you.",3.4);break;
    case K::Slide:
        if(s.onTape()){
            t.tapeAt=-1.;say("Tape stopped. It's under Things you found in Pause.");
        }else{
            p.record=true;t.tapeAt=0.;fx=Sound::Whirr;
            say("Watch for three lights. Hear the tape again in Pause.",2.);
        }
        break;
    case K::Cable:{
        auto& b=p.boss;Rig arm=b.stage?Rig::ClawR:Rig::ClawL;
        if(b.phase!=Boss::Exposed||!tied(p,arm))return reject("First hold the arm with a loop.");
        setCatch(arm);
        auto& mm=p.mechanisms[index(arm)];
        mm.tied=false;p.spare=std::min(capacity,p.spare+1);
        ++b.stage;b.clock=0.;b.net={};b.tip={};
        b.phase=b.stage==2?Boss::Down:Boss::Seek;fx=Sound::Spark;
        say(b.stage==2?"Both plugs free. Make a giant sling!":"One arm down! Try the other socket.",3.1);break;}
    case K::Shutter:
        if(!p.cover&&(!streetShelter(s.pos)||s.pos.y>slatFront-.39))
            return reject("Step inside before pulling the shutter.");
        p.cover=!p.cover;fx=Sound::Slide;break;
    case K::Shelter:
        say("A chalk arrow follows the canal towards the three lights.",4.6);fx=Sound::Page;break;
    case K::Arthur:
        p.met=true;t.wave=0;fx=Sound::Wave;say("Arthur gives you a little wave. Just like the technician.",3.7);break;
    case K::Response:
        if(t.wave<.82)return reject("Arthur is waving to you.");
        p.waved=true;t.wave=0;s.pose.wave=2.18;fx=Sound::Salute;say(welcome,15.12);break;
    case K::Accept:
        if(t.wave<15.12)return reject("Arthur is telling you about his island.");
        p.offer=true;say("Aye! I'll wait for you by the boat.",4.);fx=Sound::Bell;break;
    case K::Boat:
        if(!p.offer)return false;
        if(!idle(s))return reject("Ring the boarding bell from the deck.");
        enter(Room::Crossing);return true;
    default:return homeAction(n);
    }
    contact(n.p,fx);changed();return true;
}
bool World::hang(const Node& n){
    auto r=s.room();auto& c=s.clock;
    bool catchGutter=r==Room::Pursuit&&n.key.kind==Kind::Ladder&&s.hand.mode==Work::Free&&
                     (s.pose.motion==Motion::Bounce||s.pose.motion==Motion::Air);
    if(!idle(s)&&!catchGutter)return reject("Stand on the marked edge first.");
    V to{};double time=1.58;Motion move=Motion::Swing;
    if(r==Room::Fan){
        if(!s.safe(Rig::Blower)||s.pos.x<4.47||s.pos.x>6.61)return reject("Stop the fan and stand by the water.");
        to={11.17,.05,0};
    }else if(r==Room::Current){
        if(!s.safe(Rig::Platform))return reject("The centre platform is still moving.");
        if(n.key.item==0&&s.pos.x<3.56){to={6.96,0,.26};}
        else if(n.key.item==1&&footprint(s.pos,6.96,0,2.23,2.05))to={11.786,.03,0};
        else return reject("Use the bar in front of you.");
    }else if(r==Room::Lift){
        move=Motion::Rise;
        if(!n.key.item&&s.pos.x<4.1){
            c.falling=true;to={6.393,.196,2.6};
        }else if(n.key.item==1&&s.safe(Rig::Catch)&&s.pos.z>2.41)to={11.71,.21,0};
        else return reject("Hold the emergency catch before crossing.");
    }else if(r==Room::Pursuit){
        if(n.key.kind==Kind::Ladder){
            if(s.pos.x>23.41)return false;
            to={23.16,.23,-1.14};move=Motion::Scramble;time=1.17;
        }else{
            if(s.pos.x>=6.46||s.pos.z<-.2)return reject("Stand on the first roof.");
            to={12.12,0,-1.09};time=1.76;
        }
    }else if(r==Room::Bridge){
        if(!s.down(Camera::Tracker))return reject("Fold the last tracker first.");
        if(!n.key.item&&s.pos.x<5.16)to={8.25,0,0};
        else if(n.key.item==1&&footprint(s.pos,8.29,0,2.01,3.52))to={14.02,0,0};
        else return reject("Use the cable just ahead.");
    }else return false;
    advanceArc({},to,time,move,n.p);sound(Sound::Pull,n.p);return true;
}
bool World::swingFree(V at)const{
    return at.z> -14.8;
}
void World::crossCheck(){
    auto& c=s.clock;V pos=s.pos;auto& p=s.p;
    auto foot=s.pose.motion==Motion::Ground;
    if(foot){
        const auto r=s.room();
        const int level=r==Room::Fan?int(pos.x>8.):
            r==Room::Current?int(pos.x>4.6)+int(pos.x>9.):
            r==Room::Bridge?int(pos.x>6.17)+int(pos.x>10.89):
            r==Room::Lift?int(pos.x>4.78)+int(pos.x>9.26):c.hop;
        if(level!=c.hop&&!(r==Room::Bridge&&p.joined)){
            fail(Cause::Shaft,"Use the overhead grips to cross. Your kit is safe.");return;
        }
    }
    auto stepOn=[&](bool occupied,Rig r){
        if(occupied&&!c.danger)lever(r,true);
        if(!occupied&&c.danger)release(r);
    };
    switch(s.room()){
    case Room::Press:{
        bool pressed=(c.cart>.723)||(foot&&footprint(pos,7.62,0,3.811,6.55));
        stepOn(pressed,Rig::West);stepOn(pressed,Rig::East);c.danger=pressed;
        if(pos.x>5.55&&pos.x<9.73){
            for(Rig r:{Rig::West,Rig::East})if(!s.safe(r)&&pressTravel(s,r)>=firingLine(r))
                fail(Cause::Pressed,"Squished! Test both sides with the trolley.");
        }
        break;}
    case Room::Laser:{
        bool in=pos.x>4.26&&pos.x<10.93;
        stepOn(in,Rig::Laser);c.danger=in;
        if(in){
            for(double x:{6.12,7.94,9.76})if(std::abs(pos.x-x)<.201&&
               (!s.safe(Rig::Laser)||std::abs(pos.y-laserGap(s))>.745)){
                fail(Cause::Beam,"Tagged! Follow the gap with striped edges.");break;
            }
        }
        if(pos.x>=10.17&&s.safe(Rig::Laser)&&foot)c.hop=1;
        break;}
    case Room::Fan:{
        bool start=pos.x>4.426;
        stepOn(start,Rig::Blower);c.danger=start;
        if(start&&!s.safe(Rig::Blower)&&s.mech(Rig::Blower).travel>.8){
            s.pos.x-=tick*8.97;c.attention+=tick;
            if(c.attention>.26||s.pos.x<=4.46)fail(Cause::Draft,"Whoosh! Take the long way round the guide wheel.");
        }
        if(pos.z<-.86&&s.pose.motion==Motion::Air)fail(Cause::Bath,"Splash! Reach for the bar overhead.");
        break;}
    case Room::Flood:
        c.water=clamp(c.water+tick*(c.flood?.51:-.641));
        if(c.flood&&c.water>.74&&!s.recover){
            c.attention+=tick;if(c.attention>33.)fail(Cause::Bath,"Try the fresh loop by the inlet.");
        }else c.attention=0.;
        break;
    case Room::Current:{
        bool start=pos.x>2.36;stepOn(start,Rig::Platform);c.danger=start;
        if(s.pose.motion==Motion::Air&&pos.z<-.32)fail(Cause::Floor,"Static hair day! Aim for the high bar.");
        if(!s.safe(Rig::Platform)&&foot&&pos.x>3.52)fail(Cause::Floor,"The platform slid away. Tie its motor first.");
        break;}
    case Room::Furnace:{
        bool start=pos.x>4.72;
        stepOn(start,Rig::Belt);stepOn(start,Rig::Burner);c.danger=start;
        if(start&&foot&&!s.safe(Rig::Belt)&&s.mech(Rig::Belt).travel>.8){
            s.pos.x-=tick*6.8;c.attention+=tick;
            if(c.attention>.48||s.pos.x<=4.737)fail(Cause::Heat,"The belt runs the wrong way. Stop the release.");
        }
        if(pos.x>7.21&&!s.safe(Rig::Burner)&&s.mech(Rig::Burner).travel>.8)
            fail(Cause::Heat,"Hot socks! Hold the furnace control too.");
        break;}
    case Room::Lift:
        if(pos.x>2.92&&pos.x<4.&&foot&&!c.falling)c.falling=true;
        if(c.falling&&!s.safe(Rig::Catch)){
            c.lift+=tick*(p.fuse?.44:.84);
            if(foot&&pos.x<4.14)s.pos.z=-c.lift;
            if(c.lift>=4.01&&s.pos.x<4.1&&foot)fail(Cause::Shaft,"Catch the overhead beam before the lift drops.");
        }
        if(pos.z<-4.31)fail(Cause::Shaft,"The safety net caught you. Try the beam.");
        break;
    default:break;
    }
}
}
