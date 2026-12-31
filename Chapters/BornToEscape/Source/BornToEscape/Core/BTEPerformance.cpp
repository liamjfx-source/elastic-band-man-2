#include "BTEPerformance.h"
namespace bte {
namespace {
void littleWave(Blocking& a,V p,double f,double wrist){
    // A small effort to lift the hand and a pause before the return.
    a.place(1,p+V{.23,.42+wrist*.84,1.556-.02*std::cos(17.*wrist)}.spun(a.yaw),f);
    a.palm=f;a.open=f;a.tilt+=.137*f;a.nod+=.112*f;
    a.turn+=.09*f;a.lean-=.035*f;
}
}
Blocking directCoil(const World& w,const Director& d){
    auto& s=w.state();auto& m=s.pose;
    Blocking a;a.base=origin(s.room());a.body=s.pos+a.base;a.yaw=s.yaw;
    if(s.intro()){
        auto f=frame(s.movie,w.options.lowerMotion);
        a.yaw=-.52*ramp(s.movie,12.61,15.77)*(1-ramp(s.movie,20.22,21.7));
        a.height=.853+.147*f.wake;
        a.nod=-.44*(1.-f.wake)-.19*f.lock+.172*ramp(s.movie,38.8,40.65);
        a.tilt=.18*ramp(s.movie,13.,16.)*(1.-f.retreat);
        a.lean=.23*(1.-f.wake);
        a.place(0,{.061,-.654,1.08},f.lock);
        if(s.movie<14.){
            double flex=ramp(s.movie,9.6,11.42)*(1.-ramp(s.movie,13.03,14.));
            a.place(1,s.pos+V{.29,.32,.97+.227*f.wake},flex);
            a.open=f.wake*flex;
        }else littleWave(a,s.pos,f.coil,handshake(s.movie,s.movie>30.?40.17:18.29));
        return a;
    }
    if(s.resting()){
        double t=sleepTime-s.clock.rest;
        double down=ramp(t,.08,1.27)*(1.-ramp(t,3.72,sleepTime));
        a.yaw=pi;
        // Lie back with the trainers at the open end of the sleeping bag.
        // The root pivot used by ABTECoil is 73 cm above the foot origin.
        a.somersault=-.5*pi*down;
        a.body+=Z*(.225-.425*down+.014*std::sin(3.37*t)*down);
        a.lean=.194*std::sin(pi*down);a.rate=.421;
        a.tilt=.14*down;a.nod=.071*down+.048*std::sin(4.*t);
        a.height=1.-.048*down;
        return a;
    }
    double stride=s.vel.flat().len();
    double u=m.duration>0.?clamp(m.elapsed/m.duration):0.;
    double reach=ramp(.58-m.reach,0.,.103)*ramp(m.reach,0.,.226);
    if(m.motion==Motion::Seat){
        if(s.room()!=Room::Crossing)return a;
        double time=s.clock.elapsed,q=s.clock.travel,isle=time-boarding-passage;
        if(time<2.9){
            a.clip="Walk";a.rate=time<1.55?.81:.697;
            a.nod=-.174*ramp(time,1.03,1.41);
            a.yaw=bearing(apron(time+.04,m.start)-apron(std::max(0.,time-.04),m.start));return a;
        }
        if(time<boarding||isle>.51){
            bool leave=isle>.51;
            double t=leave?clamp((isle-.51)/(stepAshore-.51)):clamp((time-2.9)/(boarding-2.9));
            a.clip=t<.56?"Jump":t<.84?"Fall":"Land";
            a.phase=t<.56?t/.56:t<.84?(t-.56)/.28:(t-.84)/.16;a.loop=false;
            a.trail=.16*std::sin(t*pi);a.tilt=(leave?-.15:.12)*std::sin(t*pi);return a;
        }
        a.clip="Lift";a.rate=.7;
        // Settle a palm on the thwart, turn to Arthur and follow his pointing hand.
        double turn=ramp(q,.31,.451)*(1.-ramp(q,.582,.693));
        double lookUp=ramp(q,.635,.74)*(1.-ramp(q,.807,.894));
        a.yaw=boatYaw(q)+1.15*turn;
        a.turn=.561*turn-.491*lookUp;a.tilt=.106*lookUp;
        a.nod=.054*std::sin(time*1.84)+.084*lookUp;
        a.place(1,boatAt(q)+V{-.157,.422,.694}.spun(boatYaw(q)),
                ramp(time,boarding,boarding+.53)*(1.-ramp(isle,0.,.41))*(1.-turn));
        return a;
    }
    if(m.motion==Motion::Swing||m.motion==Motion::Rise||m.motion==Motion::Scramble){
        bool climb=m.motion!=Motion::Swing;
        a.clip=climb?(u<.24?"Grab":"Climb"):(u<.15?"Grab":u>.91?"Release":"Hang");
        a.phase=climb?u:-1.;a.loop=!climb;
        double force=ramp(u,0.,.113)*(1.-ramp(u,climb?.673:.907,1.));
        V side=Y.spun(a.yaw);
        for(int i=0;i<2;++i)a.place(i,m.anchor+side*(i?.19:-.19),force);
        a.height=1.+.183*force;a.trail=(climb?.22:.51)*force;
        a.nod=.12*force;return a;
    }
    if(m.motion==Motion::Roll){
        // Draw up short before the centre of the roll reaches the padded
        // crossbar. The angular turn and the squeeze share a level pivot.
        a.tuck=ramp(u,0.,.304)*(1.-ramp(u,.737,1.));
        a.somersault=2.*pi*ramp(u,.113,.891);
        a.clip="Land";a.phase=.29;a.loop=false;return a;
    }
    if(m.motion==Motion::Squeeze){
        a.narrow=1.-.69*ramp(u,0.,.18)*(1.-ramp(u,.81,1.));
        a.clip="Walk";a.tilt=.11*std::sin(u*pi);return a;
    }
    bool flight=m.motion==Motion::Stretch||m.motion==Motion::Giant||m.motion==Motion::Bounce;
    if(flight){
        a.clip=u<.19?"Release":"Grapple";
        double straighten=std::sin(u*pi);
        a.trail=straighten*.91;a.lean=.61*straighten;a.height=1.+.24*straighten;
        V flightAxis=(s.vel-Z*(g*m.elapsed)).unit();
        for(int i=0;i<2;++i){
            double sign=i?1.:-1.;
            V target=s.pos+Z*1.19+flightAxis*(1.29+straighten*.28)+Y.spun(a.yaw)*(.32*sign);
            a.place(i,target,straighten*.91);
            if(m.motion==Motion::Bounce&&u<.137&&s.room()==Room::Training)
                a.place(i,m.anchor+Y*.18*sign,1.-ease(u/.137));
        }
        return a;
    }
    if(m.motion==Motion::Air){a.clip=s.vel.z>0.?"Jump":"Fall";a.loop=false;}
    else if(m.settle>0.){a.clip="Land";a.loop=false;a.phase=clamp(1.-m.settle/.36);}
    else if(d.stretching){a.clip="Stretch";a.phase=.74;a.loop=false;a.yaw=d.yaw;}
    else if(stride>.093){
        a.clip=stride>4.46?"Run":"Walk";a.rate=clamp(stride/(stride>4.46?7.2:4.2),.45,1.33);
    }
    auto& h=s.hand;
    bool cuff=s.room()==Room::Chamber&&!s.p.free;
    if(cuff){
        a.yaw=0.;
        a.place(0,{.061,-.654,1.08});
        a.turn=-.08;
    }
    bool wave=m.wave>0;
    if(wave)littleWave(a,s.pos,hello(2.18-m.wave),flutter(2.18-m.wave));
    else if(loaded(h.mode)){
        a.clip="Stretch";a.loop=false;a.phase=.19+.79*h.draw;
        a.yaw=h.yaw;a.lean=-.224*h.draw;a.height=1.-.092*h.draw;
        for(int i=0;i<2;++i){
            V delta=Y.spun(h.yaw)*(i?1.:-1.);
            if(h.rig==Rig::Giant){
                // Grips sit in front of the shoulder pad. Lock hands only
                // after stepping between the two wrists.
                a.yaw=0.;
                a.place(i,giantGrip(w.pullPoint(),i),ramp(h.stepIn,.02,.78));
                a.nod=.387*ramp(h.draw,0.,.85);
                a.lean=-.134*h.draw;
            }else a.place(i,w.pullPoint()+delta*.089);
        }
    }else if(task(h.mode)){
        V point=spoolTip(w);
        if(h.mode==Work::Wound){
            auto post=w.anchors(h.rig);
            double r=h.rig==Rig::Giant?.166:.062;
            point+=aim(5.*pi*h.wound)*r*ease(h.wound*2.);
            if(h.wound>.98)point=(h.reverse?post.a:post.b)-X*r;
        }
        a.place(1,point);a.nod=-.122;
    }else if(reach>0.){
        int hand=(cuff||(m.contact-s.pos).dot(Y.spun(a.yaw))>0.)?1:0;
        a.place(hand,m.contact,reach);a.lean=.154*reach;
        a.nod=clamp(slope(m.contact-s.pos-Z*1.25),-.36,.24)*reach;
        a.height=1.+clamp(distance(s.pos+Z*1.21,m.contact)-.74,0.,3.)*.039*reach;
    }
    if(s.recover>0.){
        a.tilt=.23*s.recover;a.nod=-.23;a.height=.956;
        if(s.trouble==Cause::Pressed){
            // A brief accordion squash and elastic spring, all within the rig.
            double t=1.04-s.recover;
            double kink=ramp(t,0.,.181)*(1.-ramp(t,.36,.879));
            a.narrow=1.-.572*kink;a.height=1.+.191*kink;
            a.tilt=.089*std::sin(t*27.8);a.turn=.18*kink;
            a.body.z+=.289*std::max(0.,std::sin(pi*clamp((t-.33)/.71)));
        }
    }
    return a;
}
}
