#include "BTEStage.h"
namespace bte::art {
namespace {
// Emboss the same open cuff and hinge rivet on the panel and on the metal
// cuff itself. Seen from the chamber, the gap opens upward in both places.
void cuffMark(Mill& m,V p,double radius,Ink ink){
    m.ring(p,X,radius,radius*.165,ink,22,2.295,7.12);
    V hinge=p-Z*radius;
    m.tube(hinge+X*.001,hinge-X*(radius*.115),radius*.257,ink,11);
    for(double side:{-1.,1.}){
        V tip=p+Y*side*radius*.672+Z*radius*.741;
        m.bar(tip-X*.001,tip+Z*radius*.33-Y*side*radius*.17,radius*.34,radius*.32,ink);
    }
}
}
void shackle(Mill& m,V p,int side){
    auto hand=m.newPart("Solenoid cuff",[side,p](const Cue& c){
        double end=c.play.intro()?c.film.lock:c.p().free?0.:1.;
        double compression=(side<0?end:c.play.mech(Rig::Cuff).travel);
        return about(p,Z,side*(1.-compression)*1.12);
    });
    m.tube(p-Y*side*.14,p+Y*side*.18,.062,dark);
    if(side<0){
        m.tube(p-X*.019,p-X*.081,.077,bronze,17);
        m.tube(p-X*.082,p-X*.086,.064,dark,17);
        cuffMark(m,p-X*.088,.039,mint);
    }
    hand.ring(p+X*.096,Y,.119,.031,brass,23,-2.,2.);
    for(double k:{-1.,1.})hand.tube(p+Z*k*.11,p+Z*k*.11+X*.104,.028,iron);
}
void gripArm(Mill& m,V a,V b,double r,Ink base){
    V c=blend(a,b,.52);
    m.tube(a,b,r*.55,zinc,12);m.tube(a,c,r,base,14);
    for(double t:{.08,.44,.51,.88})m.tube(blend(a,b,t),blend(a,b,t+.038),r*1.11,bronze,12);
    for(V q:{a,b}){
        m.orb(q,r*1.22,iron,12);
        m.bolt(q-X*r,-X,r*.44,brass);m.bolt(q+X*r,X,r*.44,brass);
    }
}
void logbook(Mill& m,V p){
    m.plate(p+Z*.018,{.38,.55,.036},walnut,.008);
    for(double k:{-1.,1.}){
        V pt=p+V{0,.135*k,.051};
        m.plate(pt,{.353,.26,.03},sheet,.004);
        for(int j=0;j<7;++j){
            V here=pt+X*(j*.018-.144)+Z*.017;
            m.plate(here,{.002,.119+noise(j)*.095,.001},bronze);
        }
    }
    m.type("001",p+V{.122,-.121,.069},Y,X,.052,red);
    m.type("DR VOSS",p+V{.125,.13,.069},Y,X,.023,dark);
    // He drew the chamber, the gate and the three beams on the flyleaf.
    for(int j=-1;j<=1;++j)m.bar(p+V{.052,.126,.069},p+V{-.013,.126+j*.075,.069},.004,.001,bronze);
    for(int j=0;j<3;++j)m.ring(p+V{.011,-.172+.044*j,.073},Z,.036,.004,loops[j],14);
}
namespace {
void chassis(Mill& m){
    // Service opening remains clear between 69.6 and 160.5 cm.
    for(double z:{.012,3.32,3.46}){
        m.ring({-.14,0,z},Z,1.465,.066,bronze,52);
        m.ring({-.14,0,z+.048},Z,1.485,.012,brass,52);
    }
    for(int k=1;k<8;++k){
        double angle=k*pi/4.;
        V a=V{-.14,0,0}+aim(angle)*1.52;
        m.tube(a,a+Z*3.42,.041,iron,12);
        for(double z:{.06,1.43,3.24})m.tube(a+Z*z,a+Z*(z+.083),.065,brass,10);
        if(k<7){
            V b=aim(angle+pi*.25)*1.49-X*.14;
            m.quad(a,b,b+Z*3.3,a+Z*3.3,clear);
        }
    }
    m.cone({-.14,0,3.31},{-.14,0,3.78},1.49,1.,iron,44);
    m.tube({-.14,0,3.28},{-.14,0,3.34},.86,warm,32);
    m.tube({-.14,0,3.77},{-.14,0,6.25},.44,dark,20);
    for(int j=0;j<7;++j){
        V root=V{-.14,0,3.59}+aim(pi*j*.32)*.84;
        V far=V{2.4+.21*j,-4.56,5.9};
        m.bend(root,root+V{-.65,0,3.27},far,.035+.011*(j%3),j%2?black:copper,18);
    }
    auto door=m.newPart("Retracting service glass",[](const Cue& c){
        return Transform{Z*(3.32*ease(c.play.clock.door))};
    });
    for(double z:{.074,.66,1.842,3.27}){
        door.tube({1.154,-1.16,z},{1.154,1.16,z},.037,bronze,16);
        for(double k:{-.95,-.62,.62,.95})door.bolt({1.114,k,z},-X,.011);
    }
    for(double k:{-1.,1.}){
        V at{1.16,k*1.11,0};
        door.tube(at,at+Z*3.34,.051,bronze);
        door.tube(at+Z*.031,at+Z*.17,.089,brass,12);
        for(int j=0;j<6;++j)
            door.tube(at+Z*(2.1+j*.16),at+Z*(2.11+j*.16),.059,steel,12);
    }
    for(auto h:{std::pair<double,double>{.086,.65},{1.874,3.27}}){
        door.quad({1.156,1.09,h.first},{1.156,-1.09,h.first},{1.156,-1.09,h.second},{1.156,1.09,h.second},clear);
    }
    // Reflections sit on the curved upper housing, never on the character.
    auto reflection=m.newPart("Three slow reflected ribbons",[](const Cue& c){
        if(!c.play.intro()||c.t<38.7)return hide(true);
        return Transform{{0.,.31*c.film.lights.x,0.}, {},.84+.1*c.film.lights.intensity};
    },false);
    for(int k=0;k<3;++k)reflection.bend({1.15,.44+k*.12,1.98},{1.24,.56+k*.11,2.07},{1.19,.93+k*.06,2.28},.006,warm);
    for(double k:{-1.,1.}){
        V a{-.54,k*1.41,1.95},b{-.26,k*.997,1.09},c{-.035,k*.654,1.08};
        // The strain comes off the cuff first. Its carriage lifts the two
        // articulated arms clear of the player and the camera on release.
        auto first=m.parts.size();
        auto carriage=m.newPart("Cuff motor return");
        gripArm(carriage,a,b,.063,petrol);gripArm(carriage,b,c,.052,iron);
        shackle(carriage,c,int(k));
        cable(carriage,a,c,.46,black,.018);
        for(auto i=first;i<m.parts.size();++i){
            auto& item=m.parts[i];
            item.animate=[pose=std::move(item.animate)](const Cue& q){
                double up=q.p().free?ramp(q.play.clock.door,0.,.659):0.;
                return Transform{Z*(1.082*up)}*(pose?pose(q):Transform{});
            };
        }
        m.tube(a+Y*(k*.078)-Z*.086,a+Y*(k*.078)+Z*1.16,.049,bronze);
        m.tube(a+Y*(k*.078)+Z*1.05,a+Y*(k*.078)+Z*1.223,.088,iron);
    }
    m.light({-.07,.01,3.11},0xffdaa1,510.,4.2,{0,0,-1.},42.,true);
    m.light({.72,.22,1.95},0xe9faff,52.,2.96);
}
void prototype(Mill& m,V p){
    // A test jig containing only elastic fingers and a half-wound palm.
    m.plate(p+Z*.018,{.31,.29,.034},walnut,.009);
    for(int k=0;k<4;++k){
        V a=p+V{0,-.067+.043*k,.061};
        double l=.086+.037*std::sin(k);
        m.tube(a,a+X*l,.014,brass,7);
        spiral(m,a,a+X*l,.017,.005,7,loops[k%3]);
    }
    for(int i=0;i<7;++i)m.ring(p+V{-.04,0,.062}+X*(i*.011),X,.048,.005,loops[i%3],12);
    m.tube(p+V{.13,.112,.036},p+V{.13,.112,.258},.009,brass,10);
    m.tube(p+V{.13,.112,.258},p+V{.029,0,.258},.011,iron);
    m.ring(p+V{-.054,0,.26},Z,.087,.008,brass,24);
    m.tube(p+V{-.054,0,.258},p+V{-.054,0,.261},.08,clear,24);
}
}
void chamber(Mill& m,bool broadcast){
    chassis(m);liftEntrance(m);
    station(m,{2.035,0,0},3.39,.98,petrol);
    for(double y:{-.81,0.,.81})drawer(m,{1.54,y,.672},.778,.414,jade,false);
    V tv=monitor;
    m.plate(tv+V{.136,0,0},{.257,.565,.359},dark,.034);
    brassFrame(m,tv+X*.021,{.032,.529,.321},iron);
    m.plate(tv+V{.117,0,-.411},{.109,.125,.466},dark,.024);
    m.plate(tv+V{.11,0,-.61},{.234,.389,.051},bronze,.018);
    // The feed exists only on the film set. Once the player takes over,
    // the monitor has the same signal after a skip, a reload or a full film.
    m.quad(tv+V{-.008,.228,-.129},tv+V{-.008,-.228,-.129},
           tv+V{-.008,-.228,.129},tv+V{-.008,.228,.129},
           broadcast?Ink{0xffffff,Finish::TV}:Ink{0x0c2837,Finish::Glow},false);
    if(!broadcast){
        auto sign=m.offset(tv-X*.009);
        sign.text("FOLLOW THE LIGHTS",{0,0,.087},.029,mint,.82);
        sign.text("FREEDOM BRIDGE",{0,0,-.091},.024,cold,.8);
        sign.bar({0,-.196,-.039},{0,.196,-.039},.001,.004,cold);
        for(int side:{-1,1}){
            V pier{0,side*.127,.052};
            sign.bar(pier,pier-Z*.112,.006,.002,cold);
            sign.bend(pier,pier-Y*(side*.055)-Z*.085,V{0,0,-.026},.0017,cold,8);
            sign.bend(pier,pier+Y*(side*.04),V{0,side*.193,-.04},.0016,cold,6);
        }
        for(int k=0;k<3;++k){
            V bulb=tv+V{-.012,(k-1)*.051,.011};
            m.ring(bulb,X,.012,.0014,white,14);
            auto pulse=m.newPart("Bridge signal on monitor",[k,bulb](const Cue& c){
                auto sweep=torches(c.t,c.calm);
                double radius=c.calm?1.:(sweep.pulse==k+1?.41+.59*sweep.intensity:.41);
                return Transform{bulb*(1.-radius),{},radius};
            },false);
            pulse.orb(bulb,.008,warm,10);
        }
    }
    m.orb(tv+V{-.009,-.231,-.136},.006,mint);
    m.light(tv-X*.12,0x8ccdec,9.,1.51);
    gauge(m,{2.23,-.493,1.522},.15,.64);
    gauge(m,{2.23,-.807,1.522},.124,.38);
    m.plate({2.4,-.652,1.29},{.263,.668,.66},petrol,.033);
    for(int i=0;i<5;++i)tap(m,{2.248,-.37-i*.13,1.216},.033,i==3?red:black);
    articulated(m,{1.95,1.18,.96},true);
    prototype(m,{2.18,1.444,.96});
    teacup(m,{1.929,-.826,.962});
    const V note{1.744,1.012,.96};
    auto pad=m.newPart("First page",[note](const Cue& c){
        return about(note+X*.133,Y,c.calm?0.:.78*std::sin(pi*c.play.clock.pageTurn));
    });
    notepad(pad,note);
    auto mark=m.newPart("Technician's annotation",[](const Cue& c){return hide(!c.p().notes);});
    mark.plate(note+V{-.037,0,.002},{.174,.171,.004},sheet);
    mark.type("TIE IT",note+V{-.012,0,.005},Y,X,.019,jade);
    mark.type("FIRST",note+V{-.058,0,.005},Y,X,.019,jade);
    mechanism(m,Rig::Cuff);
    auto button=m.newPart("Open cuff button",[](const Cue& q){
        auto& r=q.play.mech(Rig::Cuff);
        return Transform{X*(.026*ramp(.82-r.attempt,0,.08)*ramp(r.attempt,.38,.62))};
    });
    tap(button,{1.664,.73,1.12},.097,mint);
    button.tube({1.619,.73,1.12},{1.598,.73,1.12},.073,jade,22);
    cuffMark(button,{1.595,.73,1.12},.048,cream);
    m.plate({1.748,.73,1.065},{.145,.262,.213},iron,.018);
    auto moving=m.newPart("Reel ratchet",[](const Cue& q){return about({1.94,-1.51,1.06},Z,q.p().reel?1.9:0.);});
    loopSpool(moving,{1.94,-1.51,.96},.111,.194,lemon);
    loopSpool(m,{2.227,-1.52,.96},.091,.24,azure);
    loopSpool(m,{2.253,-1.228,.96},.119,.209,berry);
    V post{1.76,-1.2,.96};
    m.tube(post,post+Z*.18,.033,brass,14);
    auto first=m.newPart("First spare loop",[](const Cue& q){return hide(q.p().found);});
    for(int j=0;j<4;++j)first.ring(post+Z*(.16+j*.011),Z,.069,.006,lemon,18);
    first.ring(post+Z*.122,Z,.082,.008,warm,23);
    first.light(post+V{-.088,-.061,.256},0xffdb80,2.,.54);
    m.tube({1.72,-.97,.96},{1.72,-.97,1.113},.029,dark);
    auto handle=m.newPart("Clamp pivot",[](const Cue& q){return about({1.72,-.97,1.09},X,q.p().clamp?0.:-1.08);});
    handle.bar({1.72,-.97,1.1},{1.74,-1.163,1.159},.029,.027,brass,.005);
    handle.orb({1.72,-.97,1.099},.042,red);
    auto spare=m.newPart("Recessed service spool",[](const Cue& q){return hide(!q.p().found);});
    spiral(spare,post+Z*.025,post+Z*.137,.056,.007,9.,lemon);
    // Two gouges are visible on hook two even when selected first.
    auto fixed=pairFor(Rig::Cuff);
    for(int j=0;j<=1;++j){
        auto end=j?fixed.b:fixed.a;
        V plate=end+V{-.126,0,-.072};
        m.plate(plate,{.018,.119,.071},dark,.005);
        for(int stripe=0;stripe<=j;++stripe){
            V notch=plate+V{-.011,.032*(stripe-.5*j),0};
            m.plate(notch,{.007,.012,.048},warm);
        }
    }
    m.tube({3.07,1.92,0},{3.07,1.92,1.05},.058,iron);
    auto safety=m.newPart("Safety dog",[](const Cue& q){return about({3.07,1.92,1.0},X,q.play.mech(Rig::Cuff).caught?.82:0.);});
    wheel(safety,{3.07,1.92,1.0},-X,.154,jade);
    label(m,{3.,1.92,.675},"SAFE",.046,cream);
    for(double k:{-1.,1.}){
        pump(m,{8.25,3.83*k,0},1.6,k<0?teal:petrol);
        locker(m,{11.95,3.63*k,0},6,2,jade);
    }
    m.light({1.82,-1.5,1.814},0xffcb87,58.,2.05,{-.18,.27,-1.},55.);
}
}
