#include "BTETesting.h"
#include "BTEHarbour.h"
namespace bte::art {
namespace {
constexpr V heart{11.177,0,2.274};
constexpr Ink hull{0x213c40,Finish::Lacquer},enamel{0xdfcd9c,Finish::Paint};
V elbow(const Play& s,int arm){
    double side=arm?1.:-1.;
    const auto& b=s.p.boss;
    if(b.stage==arm&&b.tip.len2()>.04)
        return blend(V{10.453,side*2.415,3.25},b.tip,.518)+V{0,side*.307,1.108};
    return {9.742,side*2.589,3.153};
}
V hand(const Play& s,int arm){
    auto& b=s.p.boss;
    if(b.stage!=arm||b.tip.len2()<.09)return collectorArm(arm);
    if(b.phase==Boss::Exposed||b.phase==Boss::Snag){
        auto g1=arm?Rig::ClawR:Rig::ClawL;
        auto pair=pairFor(g1);
        V pivot=pair.a+V{.061,0,-.38};
        return about(pivot,Z.cross((pair.a-pair.b).flat()).unit(),s.mech(g1).travel*.66).point(pair.a);
    }
    return b.tip;
}
void tread(Mill& m,V p){
    auto a=m.offset(p);
    for(double k:{-1.,1.}){
        V at{.896*k,0,.473};
        a.tube(at-Y*.353,at+Y*.353,.457,black,22);
        for(double j:{-1.,1.}){
            V hub=at+Y*(.362*j);
            a.tube(hub,hub+Y*j*.043,.311,iron,19);
            a.ring(hub+Y*j*.049,Y,.271,.035,bronze,17);
            a.bolt(hub+Y*j*.051,Y*j,.083,zinc);
        }
        for(int j=0;j<11;++j){
            double turn=k*(j-5)*pi/11.;
            auto shoe=a.offset(at,spin(Y,turn+k*pi*.5));
            shoe.plate({0,0,.465},{.137,.761,.086},tone(iron,.79+.077*(j%3)),.014);
            shoe.plate({0,0,.513},{.034,.72,.014},bronze);
        }
    }
    for(double z:{.038,.934})for(int j=-6;j<=6;++j){
        V shoe{j*.135,0,z};
        a.plate(shoe,{.126,.751,.071},iron,.007);
        a.plate(shoe+Z*.041,{.032,.744,.017},bronze);
    }
    for(int j=-2;j<=2;++j){
        V centre{j*.292,0,.408};
        a.tube(centre-Y*.339,centre+Y*.339,.151,black,14);
        a.tube(centre-Y*.372,centre+Y*.372,.103,copper,11);
    }
    a.plate({0,0,.68},{2.031,.598,.26},hull,.044);
    a.plate({.127,0,1.061},{2.468,.841,.143},hull,.054);
    a.stripe({-1.116,0,1.061},Y,Z,.718,.118,hazard,.193);
    a.tube({-1.096,0,1.254},{-1.209,0,1.254},.129,bronze,14);
    a.tube({-1.21,0,1.254},{-1.228,0,1.254},.097,warm,17);
    a.light({-1.244,0,1.256},0xffc470,123.,4.841,{-1.,0,-.27},38.);
}
void searchUnit(Mill& m){
    auto gimbal=m.newPart("Tracking turret",[](const Cue& c){
        V d=c.play.pos+Z*.95-heart;
        bool live=c.p().boss.phase!=Boss::Down;
        return about(heart,Z,live?clamp(std::atan2(-d.y,-d.x),-.892,.892):-.24)
            *about(heart,Y,live?clamp(slope(d),-.258,.18):-.537);
    });
    gimbal.egg(heart,{1.321,1.409,1.341},hull,34,21);
    for(int j=-3;j<=3;++j){
        double z=.019+j*.336;
        double rx=1.336*std::sqrt(1.-z*z/(1.348*1.348));
        gimbal.ring(heart+Z*z,Z,rx,j==0?.125:.026,j==0?enamel:bronze,39);
        if(j%2==0)for(int k=0;k<19;++k){
            V d=X.spun(k*2*pi/19.);
            gimbal.bolt(heart+Z*z+d*(rx+.015),d,.033,brass);
        }
    }
    for(double k:{-1.,1.}){
        V strip=heart+Y*(.639*k);
        double r=std::sqrt(1.-.639*.639/(1.41*1.41));
        gimbal.ring(strip,Y,1.337*r,.033,bronze,39);
        gimbal.tube(heart+Y*1.22*k,heart+Y*1.739*k,.32,dark,19);
        gimbal.tube(heart+Y*1.37*k,heart+Y*1.477*k,.448,brass,22);
        V pipe=heart+V{.722,.881*k,.847};
        gimbal.line({pipe-Z*.613,pipe,pipe+X*.183+Z*.193,pipe+X*.183+Z*.521},.072,iron,13);
        gimbal.ring(pipe+X*.183+Z*.48,Z,.076,.02,copper);
    }
    V lens=heart-X*1.466;
    gimbal.lathe(lens+X*.36,lens-X*.061,{{0,.508},{.21,.491},{.29,.502},{.77,.44},{.8,.473},
        {.99,.476},{1,.375}},iron,28);
    gimbal.ring(lens-X*.06,X,.427,.038,brass,28);
    gimbal.egg(lens,{.111,.364,.364},black,23,16);
    for(int k=-2;k<=2;++k)for(double x:{0.,1.}){
        V off=x>.5?Z:Y,d=x>.5?Y:Z;
        double len=std::sqrt(.426*.426-.16*.16*k*k);
        V start=lens-X*.158+off*(k*.16);
        gimbal.tube(start-d*len,start+d*len,.014,bronze,7);
    }
    V beaconAt=heart+Z*1.337;
    gimbal.tube(beaconAt,beaconAt+Z*.135,.199,bronze,21);
    gimbal.egg(beaconAt+Z*.194,{.135,.135,.168},red,19);
    auto beam=m.newPart("Collector active", [turn=gimbal.batch().animate](const Cue& c){
        return c.p().boss.phase==Boss::Down?hide(true):turn(c);
    },false);
    beam.egg(lens-X*.102,{.061,.198,.198},ember,17);
    beam.egg(beaconAt+Z*.202,{.142,.142,.164},ember,15);
    beam.light(lens-X*.198,0xfa5636,227.,5.5,{-1.,0,-.02},30.);
    beam.light(beaconAt+Z*.413,0xff451c,162.,2.2);
    auto off=m.newPart("Power released",[](const Cue& c){return hide(c.p().boss.phase!=Boss::Down);},false);
    off.plate({9.983,0,1.265},{.04,1.294,.09},mint);
    off.light({9.296,0,1.483},0x66ffe4,241.,4.28);
}
void grasper(Mill& m,int arm){
    double sign=arm?1.:-1.;
    V shoulder=heart+V{-.09,sign*1.652,.206};
    // Ball sockets and rod ends meet the exact simulation pivots even on impact.
    m.orb(shoulder,.391,hull,19);m.ring(shoulder,Y,.374,.053,bronze,21);
    auto knuckle=m.newPart("Retrieval elbow",[arm](const Cue& c){return Transform{elbow(c.play,arm)};});
    knuckle.orb({},.291,iron,17);knuckle.ring({},Y,.28,.041,brass,21);
    knuckle.tube(-Y*.292,Y*.292,.142,bronze);
    auto claw=m.newPart("Wrist and giant anchor",[arm](const Cue& c){
        return Transform{hand(c.play,arm)};
    });
    claw.tube(-Z*.141,Z*.346,.168,dark,21);
    claw.tube(Z*.188,Z*.296,.19,bronze,20);
    claw.ring({},Z,.154,.023,brass,24);
    for(int j=0;j<3;++j){
        double turn=j*pi*2./3.;
        auto prong=m.newPart("Padded capture jaw",[arm,turn](const Cue& c){
            auto& b=c.p().boss;
            double flex=b.stage!=arm?.296:b.phase==Boss::Grab?ramp(b.clock,.413,.68)*.77:
                b.phase>=Boss::Snag?.77:.14;
            return Transform{hand(c.play,arm),spin(Z,turn)}*about({.139,0,.099},Y,flex);
        });
        V a{.11,0,.097},b{.495,0,-.051},tip{.657,0,-.431};
        prong.bar(a,b,.142,.136,iron,.021);prong.bar(b,tip,.154,.16,hazard,.012);
        prong.tube(b-Y*.101,b+Y*.101,.108,bronze);
        for(int i=0;i<3;++i){
            V p=blend(b,tip,.261+.247*i);
            prong.tube(p,p+(tip-b)*.099,.103,black,7);
        }
        prong.egg(tip,{.115,.101,.141},black,12,7);
    }
    V socket=playerSocket(arm);
    m.tube(socket,socket+Z*.047,1.19,tone(iron,.67),32);
    for(int i=0;i<18;++i){
        double start=i*2.*pi/18.;
        m.ring(socket+Z*.06,Z,1.135,.029,i%2?hazard:steel,5,start,start+.29);
    }
    auto target=m.newPart("Lure target",[arm](const Cue& c){return hide(c.p().boss.stage!=arm);},false);
    target.ring(socket+Z*.067,Z,socketRadius,.034,mint,37);
    target.type("HERE",socket+Z*.068,Y,X,.277,cream);
    target.light(socket+Z*.444,0x61fcd6,157.,2.331);
    V anchor=pairFor(arm?Rig::ClawR:Rig::ClawL).b;
    m.tube(anchor.flat(),anchor,.116,iron,17);
    m.ring(anchor-Y*.103*sign,X,.133,.042,brass,21);
    m.tube(anchor,anchor-X*.092,.043,zinc,10);
    // The floor socket powers the wrist. Its sprung plug comes up only after a held pull.
    V p=giantCable[arm];
    m.tube(p.flat(),p.flat()+Z*.249,.215,bronze,16);
    auto openAmount=[arm](const Cue& c){
        const auto& b=c.p().boss;
        if(b.stage!=arm)return 0.;
        if(b.phase==Boss::Exposed)return 1.;
        const auto& lever=c.play.mech(wristRig(arm));
        if(!lever.tied||!lever.attempt)return 0.;
        return clamp((.82-lever.attempt)/.321);
    };
    m.ring(p.flat()+Z*.251,Z,.193,.031,iron,23);
    // A two-piece shield splits before the plug rises. The socket goes dark
    // once disconnected and has no active hit target while covered.
    for(double side:{-1.,1.}){
        auto lid=m.newPart("Power socket shield",[p,openAmount,side](const Cue& c){
            return Transform{p.flat()+Z*.282+X*side*(.106+.274*ramp(openAmount(c),0.,.42))};
        });
        lid.plate({},{.209,.469,.054},iron,.018);
        lid.plate(Z*.028,{.15,.365,.012},hull,.006);
        for(int j=-1;j<=1;++j)
            lid.bar({-.041,.101*j-.032,.041},{.041,.101*j+.032,.041},.028,.011,hazard);
    }
    auto plug=m.newPart("Power plug",[p,openAmount](const Cue& c){
        return Transform{p-Z*(1.065*(1.-ramp(openAmount(c),.41,1.)))};
    });
    plug.lathe(-Z*.86,Z*.04,{{0,.062},{.86,.063},{.893,.122},{1.,.121},{1.,0}},black,14);
    plug.tube({},{0,0,.093},.101,red,16);
    plug.ring(Z*.155,Y,.114,.03,brass,20);
    plug.ring(-Z*.064,Z,.117,.013,ember,15);
    m.tube(p.flat()+Z*.079,anchor.flat()+Z*.079,.039,black);
}
void outerWorks(Mill& m){
    using namespace dock;
    m.plate({14.958,0,3.1},{.33,11.7,6.2},masonry);
    for(int k:{-1,1}){
        m.plate({6.41,k*5.35,-.11},{16.99,1.066,.217},wet);
        m.plate({6.388,k*4.89,6.164},{17.19,.237,.451},iron);
        for(int j=0;j<6;++j){
            V p{-.967+3.024*j,k*4.815,6.223};
            m.bar(p,p-Y*k*2.76+Z*.783,.153,.19,iron);
            m.bar(p,p+X*1.282-Y*k*2.76+Z*.783,.076,.071,iron);
            m.plate(p+X*1.448-Y*k*2.213+Z*.321,{3.05,.174,.189},iron);
        }
        m.bar({-1.842,k*2.055,7.023},{15.14,k*2.055,7.023},.141,.237,hull);
        auto sash=m.newPart("Skylight escape",[k](const Cue& c){
            const auto& pose=c.play.pose;
            double f=pose.motion==Motion::Giant?ramp(pose.elapsed,.075,.284):0.;
            return about({7.,k*2.045,7.012},X,-k*f*1.831);
        });
        for(int j=0;j<9;++j){
            V p{-1.78+(j+.5)*1.857,1.061*k,7.037};
            sash.plate(p,{1.84,2.008,.023},clear);
            sash.plate(p-X*.92,{.054,2.04,.067},steel);
        }
        sash.plate({6.512,.052*k,7.043},{16.731,.083,.127},bronze);
        m.plate({6.56,3.466*k,6.575},{16.88,2.841,.063},iron);
    }
    m.light({8.712,-1.06,6.931},0x89c6ff,1254.,8.49,{.16,.21,-1.},49.,true);
    // Eave seen from above the opening. The matching chase roof starts in
    // these exact coordinates and becomes the only live route on landing.
    V root=origin(Room::Pursuit)-origin(Room::Collector);
    m.plate(root+V{2.18,0,-.197},{8.03,7.03,.397},wet,.013);
    for(int j=0;j<3;++j){
        auto bay=m.offset(root+V{13.3+10.3*j,0,-11.09-.54*j});
        harbourBlock(bay,j+13,{5.27,6.413,10.},false);
    }
    for(double k:{-1.,1.})for(int j=0;j<5;++j){
        V p{16.818+j*6.491,k*(8.87+noise(j)*5.774),-.113};
        auto bay=m.offset(p);
        harbourBlock(bay,33+j,{5.521,7.31,7.66+noise(177+j)*9.721},false);
        if(j%2==0)smokestack(m,p+Y*2.,19.37+noise(j)*8.447,j,false);
    }
    cloudDeck(m,{},false);
    squall(m,{18.,0,13.76},27.,16.,13.,588);
}
}
void sentinel(Mill& m){
    testhall::podium(m);
    outerWorks(m);
    m.plate({11.172,0,.938},{2.378,2.309,.717},hull,.117);
    for(int k:{-1,1})tread(m,{11.177,k*1.179,.006});
    searchUnit(m);
    for(int i=0;i<2;++i){
        grasper(m,i);
        auto cover=m.newPart("Docking bollard",[i](const Cue& c){
            int wave=c.p().boss.stage;
            return Transform{{3.11+1.47*wave,i?1.23:-1.23,wave==2?-1.89:0.}};
        });
        cover.plate(Z*.818,{1.043,.97,1.636},teal,.066);
        cover.plate(Z*1.507,{1.06,.979,.222},dark,.031);
        cover.stripe({-.531,0,1.516},Y,Z,.942,.171,hazard,.214);
        for(double k:{-1.,1.})cover.tube({-.416,k*.488,.026},{-.416,k*.488,1.395},.034,bronze);
        label(cover,{-.523,0,.91},"HIDE",.122,cream);
    }
}
void sentinelEffects(Mill& m,const World& w){
    const auto& s=w.state();auto& b=s.p.boss;
    for(int i=0;i<2;++i){
        double k=i?1.:-1.;
        V a=heart+V{-.09,k*1.652,.206},j=elbow(s,i),h=hand(s,i);
        gripArm(m,a,j,.196,hull);gripArm(m,j,h+Z*.251,.152,hull);
        m.bend(a+Z*.155,j+Z*.76,h+Z*.239,.034,black,9);
        m.bend(a+Z*.259,j+Z*.844,h+Z*.229,.015,copper,9);
    }
    if(b.phase==Boss::Down)return;
    auto q=threat(s);
    if(q.shape==Threat::Stripes||q.shape==Threat::Corners||q.shape==Threat::Jaws){
        V p=q.ground+Z*.127;
        bool fixed=q.shape!=Threat::Stripes;
        bool closing=q.shape==Threat::Jaws;
        const double r=q.net?netRadius:.92;
        auto ink=q.linked?mint:fixed?ember:hazard;
        for(int j=0;j<16;++j){
            double t=pi*j/8.;
            m.ring(p,Z,r,.029,ink,4,t,t+.273);
        }
        if(q.linked){
            // Interlocked rings identify the capture zone without colour.
            for(double side:{-1.,1.})m.ring(p+Y*.118*side+Z*(.022+.006*side),Z,.182,.024,cream,19);
        }else m.type(q.net?"NET":"ARM",p+Z*.003,Y,X,.147,cream);
        if(fixed&&!closing)for(double a:{-1.,1.})for(double d:{-1.,1.}){
            V corner=p+V{a*r,d*r,.041};
            m.bar(corner,corner-X*a*.292,.069,.025,cream);
            m.bar(corner,corner-Y*d*.292,.069,.025,cream);
        }
        if(closing)for(int j=0;j<3;++j){
            V axis=X.spun(j*2*pi/3.);
            V h=p+axis*blend(.62,.29,ease(b.clock/clawFinish))+Z*.054;
            for(double side:{-1.,1.})
                m.bar(h,h+axis*.277+Z.cross(axis)*(.189*side),.082,.024,cream);
        }
        if(b.phase!=Boss::NetOut)m.tube(hand(s,b.stage),p,.007,ink,5);
    }
    if(q.shape==Threat::Snared&&!q.holding&&q.remaining>.001)
        m.ring(q.ground+Z*.127,Z,socketRadius-.139,.029,warm,36,-pi*.5,-pi*.5+q.remaining*2.*pi);
    if(b.phase==Boss::NetOut){
        V p=b.net,dir=(b.target+Z*.51-collectorArm(b.stage)).unit();
        auto web=m.offset(p,along(dir));
        double extent=.18+(netRadius-.18)*ramp(b.clock,0.,.18);
        web.ring({},Z,extent,.026,lemon,22);
        for(int j=0;j<13;++j){
            V root=X.spun(j*2.*pi/13.)*extent;
            web.orb(root,.039,brass,7);
            web.bend(root,root-Z*.776,-Z*.964,.012,cream,6);
        }
        for(int j=1;j<6;++j)web.ring(-Z*(.161*j),Z,extent*std::sqrt(1.-j*j*.027),.011,cream,19);
    }
    if((b.phase==Boss::Snag||b.phase==Boss::Exposed)&&s.clock.flashAge<.621&&!w.options.lowerMotion)
        testhall::sparks(m,b.tip,s.clock.flashAge,.748,18);
}
}
