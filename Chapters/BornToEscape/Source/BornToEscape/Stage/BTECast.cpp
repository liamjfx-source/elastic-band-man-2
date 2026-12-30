#include "BTECast.h"
#include "../Core/BTEPerformance.h"

namespace bte::art::cast {
namespace {
Transform trunk(Manner s){
    V hip{0.,0.,.909};
    return Transform{s.shift-Z*s.drop}*about(hip,Y,-s.stoop);
}
Transform skull(const Manner& s){
    return trunk(s)*Transform{V{-.019,0,1.621},spin(Z,s.turn)}
        *Transform{{},spin(Y,s.nod)}*Transform{{},spin(X,s.tilt)};
}
V joints(V a,V b,double l0,double l1,V pole){
    V n=(b-a).unit();
    double l=std::max(.001,distance(a,b));
    double alongLength=clamp((l0*l0+l*l-l1*l1)/(2.*l),0.,l);
    double height=std::sqrt(std::max(0.,l0*l0-alongLength*alongLength));
    return a+n*alongLength+(pole-n*pole.dot(n)).unit()*height;
}
struct Segment {V a,b,c;};
Segment arm(const Manner& s,int i){
    double k=i?1.:-1.;
    V a=trunk(s).point({.0,k*.214,1.391}),b=s.wrist[i];
    V elbow=blend(V{.33,k*.36,-.811},V{.06,k*.38,-.95},s.palm[i]);
    return {a,joints(a,b,.303,.291,elbow),b};
}
Segment leg(const Manner& s,int i){
    double k=i?1.:-1.;
    V a=trunk(s).point({0,k*.111,.911}),b=s.feet[i];
    V pole{-1.,.21*k,-.26};
    return {a,joints(a,b,.432,.436,pole),b};
}
Transform segment(Segment s,bool bottom,double length){
    V a=bottom?s.b:s.a,b=bottom?s.c:s.b;
    return {a,along(b-a),clamp(distance(a,b)/length,.82,1.26)};
}
Transform wrist(const Manner& s,int i){
    auto pose=arm(s,i);
    V u=(pose.c-pose.b).unit(),vertical=Z+Y*s.wave[i];
    double splay=clamp(s.palm[i]);
    V d=blend(u,vertical,splay).unit();
    V wide=Y-d*d.dot(Y);
    if(wide.len2()<.001)wide=X;
    wide=wide.unit();
    return {pose.c,{wide.cross(d),wide,d}};
}
void limb(Mill& m,double len,double width,Ink fabric,bool lower,bool sleeve){
    m.egg({0,0,.036},{width*.998,width*1.018,width*1.032},fabric,12,7);
    auto surface=[&](double u,double v){
        double a=2.*pi*u;
        double ripples=.042*std::sin(36*v+std::cos(4*a))+.054*std::cos(a*6-4*v);
        double radius=width*((lower?1.:1.03)-v*(lower?.273:.173)+ripples);
        return V{radius*std::cos(a),radius*std::sin(a),len*v};
    };
    m.cloth(m.detail==2?16:10,m.detail==2?14:8,2*pi*width,len,fabric,surface,true);
    m.tube(Z*(len-.034),Z*(len+.006),width*(lower?.855:.907),tone(fabric,.886),12);
    m.line({surface(.24,.07),surface(.24,.55),surface(.24,.96)},.003,tone(fabric,1.11),5);
    if(sleeve&&lower){
        m.ring(Z*(len-.028),Z,width*.83,.004,tone(fabric,.62),14);
        m.orb({width*.846,0,len-.011},.008,brass,7);
    }
}
void palm(Mill& m,int i,Ink skin,bool straight){
    m.egg({0,0,.049},{.022,.044,.064},skin,14,9);
    m.tube({0,0,-.034},{0,0,.038},.028,skin,10);
    for(int j=0;j<4;++j){
        double y=(j-1.5)*.021*(i?1.:-1.),h=.094-.006*std::pow(j-1.314,2.);
        V a{0,y,.079},b=a+V{straight?0.:.011,y*(straight?.24:.05),h*.537};
        V c=b+V{straight?.006:.03,y*(straight?.23:0.),h*(straight?.45:-.17)};
        m.line({a,b,c},.0104,skin,9);m.orb(c,.0103,skin,8);
        m.orb(b,.0107,skin,8);
        m.egg(c+V{-.009,0,-.002},{.002,.006,.008},tone(skin,1.092),7,4);
    }
    V base{0,i?-.031:.031,.034};
    m.bend(base,base+V{.012,i?-.03:.03,.018},base+V{.025,i?-.032:.032,.06},.014,skin,7);
    m.orb(base+V{.025,i?-.032:.032,.06},.014,skin,7);
}
void boot(Mill& m,Ink trim){
    m.plate({-.048,0,-.069},{.272,.121,.051},black,.016);
    m.egg({-.075,0,-.034},{.133,.065,.054},tone(trim,.81),12,7);
    m.cone({0,0,-.068},{0,0,.093},.071,.081,trim,12);
    for(int j=0;j<3;++j)m.tube({-.085+.011*j,-.035,.013+.013*j},
                              {-.085+.011*j,.035,.013+.013*j},.004,black,5);
}
}
void perform(Mill& m,Look look,Transform stage,Performance play){
    // Group meshes are built once in bind space. Move only bones on each evaluation.
    using Pose=std::function<Transform(const Manner&)>;
    auto part=[&](const char* name,Pose bone){
        return m.newPart(name,[stage,play,bone](const Cue& c){
            auto pose=play(c);
            if(pose.shift.z<-20.)return hide(true);
            return stage*bone(pose);
        });
    };
    auto coat=part("Fitted coat",trunk);
    weathercoat(coat,look);
    auto head=part("Head",skull);
    cutaway(head,look);
    auto speech=part("Lip sync",[](const Manner& s){
        V line{-.115,0,-.068};
        return skull(s)*Transform{line-Z*.008*s.jaw,{},.811+.37*s.jaw};
    });
    speech.egg({0,0,0},{.005,.033,.011},{0x331923,Finish::Skin},15,7);
    speech.bend({0,-.029,.003},{-.009,0,-.021},{0,.029,.003},.0031,
                {0xa15446,Finish::Skin},7);
    speech.egg({-.005,0,.005},{.001,.022,.002},{0xe6d1b8,Finish::Skin},10,5);
    auto visible=part("Human gaze",[](const Manner& s){return skull(s)*hide(s.blink>.7);});
    auto blinking=part("Human blink",[](const Manner& s){return skull(s)*hide(s.blink<=.7);});
    for(int i=0;i<2;++i){
        double k=i?1.:-1.;
        V centre{-.092,.042*k,.008};
        visible.egg(centre,{.012,.018,.008},{0xdfd2c2,Finish::Skin},13,7);
        visible.egg(centre-X*.011,{.0035,.0072,.0071},look.role==Role::Technician?umber:teal,11,7);
        visible.egg(centre-X*.014,{.001,.0037,.0043},black,9,5);
        visible.orb(centre+V{-.015,-.002,.003},.00149,white,6);
        V l=centre+V{-.008,-.019*k,0},r=centre+V{.01,.019*k,.001};
        visible.bend(l,centre+V{-.017,0,.014},r,.0029,umber,8);
        blinking.bend(l,centre+V{-.013,0,-.004},r,.0029,umber,8);
        for(bool second:{false,true}){
            auto sleeve=part("Sleeve",[i,second](const Manner& s){
                return segment(arm(s,i),second,second?.291:.303);
            });
            limb(sleeve,second?.291:.303,second?.071:.083,look.coat,second,true);
            auto legPart=part("Trouser",[i,second](const Manner& s){
                return segment(leg(s,i),second,second?.436:.432);
            });
            limb(legPart,second?.436:.432,second?.088:.109,navy,second,false);
        }
        auto fist=part("Articulated hand",[i](const Manner& s){return wrist(s,i)*hide(s.palm[i]>.37);});
        auto hand=part("Open palm",[i](const Manner& s){return wrist(s,i)*hide(s.palm[i]<=.37);});
        palm(fist,i,look.skin,false);palm(hand,i,look.skin,true);
        auto shoe=part("Heel contact",[i,k](const Manner& s){return Transform{s.feet[i],spin(Z,-k*.083)};});
        boot(shoe,look.role==Role::Arthur?navy:dark);
    }
    if(look.role==Role::Correspondent){
        auto mic=part("Microphone",[](const Manner& s){return Transform{s.wrist[1]+V{-.031,0,.046}};});
        microphone(mic,{});
    }
    if(look.role==Role::Arthur){
        auto torch=part("Arthur's lamp",[](const Manner& s){
            V d=s.lean?V{-.13,-.55,.81}:V{-.99,-.123,.048};
            return Transform{s.wrist[0],along(d)};
        });
        signal(torch,{},.291,true);
    }
}
void raise(Manner& pose,int hand,double weight,double wave){
    double k=hand?1.:-1.;
    V palm{-.431,k*.304+wave*.69,1.399-.21*std::abs(wave)};
    pose.wrist[hand]=blend(pose.wrist[hand],trunk(pose).point(palm),weight);
    pose.palm[hand]=weight;
    pose.wave[hand]=wave*2.;
    pose.tilt+=.093*weight;
}
namespace {
double blink(double t,double offset){return clamp(1.17-47.*std::abs(std::sin((t+offset)*.883)));}
}
void arthur(Mill& m,bool studio){
    const auto first=m.parts.size();
    perform(m,fisherman,{{guide.x,studio?2.37:guide.y,0},spin(Z,studio?.091:.246)},[studio](const Cue& c){
        Manner s;
        s.blink=blink(c.t,.897);
        if(studio){
            double tug=c.film.linen;
            s.wrist[0]={-.322,-.261,1.274};
            s.wrist[1]=blend(V{-.414,.017,1.163},{-.292,.033,1.836},tug);
            s.turn=.56*(1.-tug);s.nod=-.1+.19*tug;
            s.lean=true;return s;
        }
        auto& play=c.play;auto t=play.clock.wave;
        double meet=play.p.met?ease((play.p.waved?1.:t)*1.22):0.;
        double stand=ramp(play.clock.stepAside,0.,.516);
        s.drop=.514*meet*(1.-stand);s.stoop=.236*meet*(1.-stand);
        s.feet[1].x-=.294*meet*(1.-stand);
        s.feet[0].x+=.354*meet*(1.-stand);
        s.turn=clamp(std::atan2(guide.y-play.pos.y,guide.x-play.pos.x)-.246,-.69,.68);
        s.nod=-.031-.143*(1.-meet)+.073*std::sin(c.t*2.01);
        s.wrist[0]={-.443,-.286,1.367-.526*meet+.146*stand};
        s.wrist[1]={-.411,.33,.888-.57*meet+.66*stand};
        s.lean=meet>.3;
        double greeting=play.p.met?(play.p.waved?1.-ramp(t,.68,1.88):ramp(t,.13,.81)):0.;
        if(!play.p.met){
            // The free hand points down at the pair of posts while the lamp swings.
            double point=play.p.signalled?.5+.5*std::cos(2.52*c.t):0.;
            s.wrist[1]=blend(s.wrist[1],{-.616,.171,1.249},point);
            s.wrist[0].y+=.23*(torches(c.t,c.calm).x-.5);
        }
        raise(s,1,greeting,handshake(t,0.));
        const double step=play.clock.stepAside;
        for(int i=0;i<2;++i){
            double stride=std::sin(pi*ramp(step,.094+.331*i,.613+.344*i));
            s.feet[i]+=V{-.026,.194*(i?-1.:1.),.071}*stride;
        }
        s.jaw=play.p.waved&&!play.p.offer?c.vocal:0.;
        return s;
    });
    // Make space for the player to pass. The walk to the berth starts
    // on acceptance, without moving the interaction during the invitation.
    if(!studio)for(size_t i=first;i<m.parts.size();++i){
        auto& body=m.parts[i];
        body.animate=[pose=std::move(body.animate)](const Cue& c){
            double u=ramp(c.play.clock.stepAside,.109,.943);
            return Transform{V{.237,.881,0}*u}*pose(c);
        };
    }
}
void navigator(Mill& m,Transform base){
    auto first=m.parts.size();
    perform(m,helm,base,[](const Cue& c){
        Manner s;
        for(int j=0;j<2;++j)s.wrist[j]={-.41,j?.158:-.158,1.182+std::sin(c.t+.9*j)*.037};
        double pointing=ramp(c.play.clock.travel,.61,.684)*(1.-ramp(c.play.clock.travel,.827,.904));
        s.wrist[0]=blend(s.wrist[0],V{-.597,.127,1.52},pointing);
        s.turn=-.214+.14*std::sin(c.t*1.51)-pointing*.287;
        s.blink=blink(c.t,1.94);s.nod=-.06+.081*std::sin(c.t*1.32);
        return s;
    });
    // Apply one rigid hull transform after the figure's actions. All hands,
    // boots, oilskin, wheel and thwart follow the same heading and heave.
    for(size_t i=first;i<m.parts.size();++i){
        auto& body=m.parts[i];
        body.animate=[pose=std::move(body.animate)](const Cue& c){
            double q=c.play.clock.travel;
            return Transform{boatAt(q),spin(Z,boatYaw(q))} * pose(c);
        };
    }
}
void presenter(Mill& m){
    perform(m,reporter,{{13.05,0,0}},[](const Cue& c){
        Manner s;
        if(c.t>=7.&&c.t<returnToReporter)s.shift.z=-40.;
        s.turn=.049*std::sin(3.4*c.t);
        s.nod=.041*std::sin(4.51*c.t)+.064*c.vocal;
        s.stoop=.038;
        s.wrist[1]={-.309,.056,1.143+.017*std::sin(4.61*c.t)};
        s.wrist[0]={-.48,-.286,1.228+.148*std::sin(2.17*c.t)};
        s.jaw=c.vocal;s.blink=blink(c.t,1.91);
        return s;
    });
    auto lamp=m.newPart("Truck light",[](const Cue& c){return hide(c.t>=7.&&c.t<returnToReporter);},false);
    lamp.light({11.66,-.84,2.51},0xffe1b8,137.,3.45,{1.,.48,-.612},42.);
    lamp.light({14.22,.853,2.12},0x9cddff,84.,2.65);
}
}
namespace bte::art {
void labCast(Mill& m){
    using namespace cast;
    // Keep both camera splines clear of the personnel. The technician's
    // right palm meets the cylindrical wall opposite Coil's copied gesture.
    perform(m,technician,{{1.262,-1.59,0},spin(Z,-.844),.962},[](const Cue& c){
        Manner s;
        if(c.t<6.87||c.t>=26.86){s.shift.z=-50.;return s;}
        double retreat=c.film.retreat,step=1.62*retreat;
        V back{step,.57*retreat,.032*std::abs(std::sin(pi*4*retreat))};
        s.shift=back;
        for(int i=0;i<2;++i){
            double walk=std::sin(pi*4*retreat+i*pi)*std::sin(pi*retreat);
            s.feet[i]+=back.flat()+V{.235*walk,0,.098*clamp(walk)};
        }
        s.turn=-.058+.43*retreat;s.stoop=.076-.144*retreat;
        s.tilt=-.033;s.nod=-.082+.034*std::sin(c.t*1.991);
        s.wrist[0]=back+V{-.234,-.254,.991};
        s.wrist[1]=back+V{-.33,.263,1.018};
        raise(s,0,c.film.tech,handshake(c.t,15.28));
        s.blink=blink(c.t,1.109);
        return s;
    });
    perform(m,scientist,{{.456,1.875,0},spin(Z,1.318),1.041},[](const Cue& c){
        Manner s;
        if(c.t<6.87||c.t>=26.86){s.shift.z=-50.;return s;}
        double v=c.film.voss,order=ramp(c.t,20.,20.93);
        s.stoop=.094+.236*v;
        // Half-step to the side of the chamber as the two hands meet.
        double away=ramp(c.t,12.26,13.96)*(1.-ramp(c.t,19.54,20.78));
        s.shift=V{.83,-.218,0}*away;
        for(int j:{0,1})s.feet[j]+=s.shift+V{.19*(j?1.:-1.),0,.064}*std::sin(pi*away);
        s.turn=-.147+.486*order+.47*away;s.nod=-.079-.201*v;
        s.wrist[0]=s.shift+V{-.324,-.235,1.129};
        s.wrist[1]=s.shift+blend(V{-.308,.276,1.041},{-.793,.209,1.526-.526*order},v);
        s.palm[0]=order*v;s.blink=blink(c.t,.019);
        s.jaw=order*v*(.44+.42*std::sin(c.t*24.));
        return s;
    });
    auto lock=m.newPart("Voss restraint switch",[](const Cue& c){
        return about({.128,1.075,.831},X,-.813*c.film.lock);
    });
    V guard{.11,1.098,.83};
    m.tube(guard-Z*.83,guard,.041,bronze,9);
    m.plate(guard,{.142,.168,.098},dark,.014);
    lock.tube(guard,guard+Z*.24,.024,brass);
    lock.orb(guard+Z*.24,.058,red,14);
    auto fitting=m.newPart("Last band at the winding spindle",[](const Cue& c){
        if(c.t<7.1||c.t>11.78)return hide(true);
        double stroke=ramp(c.t,8.46,10.94);
        return Transform{blend(V{.034,1.151,1.49},V{-.146,.163,1.41},stroke),
                         spin(X,pi/2.+.72*stroke),1.-ramp(c.t,11.036,11.773)};
    });
    for(int j=0;j<3;++j)fitting.ring({0,0,.012*j},Z,.181,.009,berry,30);
    m.light({.89,-.258,2.729},0xf8cc7d,166.,3.3,{-.08,-.21,-1.},52.);
}
void broadcast(Mill& m,const World& w){
    auto& s=w.state();
    if(s.movie>=6.94&&s.movie<26.85){
        // The winding machine finishes the last turn as the hand wakes.
        double drop=ramp(s.movie,7.1,9.82)*(1.-ramp(s.movie,11.076,13.13));
        if(drop>.012){
            V rail{.395,.289,3.22},jaw=blend(rail,V{-.17,.413,1.571},drop);
            m.tube(rail,jaw,.022,brass,8);
            m.tube(jaw,jaw-Y*.229,.023,iron,8);
            m.ring(jaw-Y*.229,X,.042,.012,brass,12);
        }
    }
}
}
