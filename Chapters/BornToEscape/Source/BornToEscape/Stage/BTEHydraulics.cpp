#include "BTETesting.h"
namespace bte::art::testhall {
namespace {
void box(Mill& m){
    for(int i=0;i<5;++i){
        for(double k:{-1.,1.}){
            m.plate({.226*(i-2),k*.529,0},{.224,.037,.481},tone(oak,.81+noise(i)*.28),.003);
            m.plate({k*.566,.211*(i-2),0},{.039,.209,.487},tone(walnut,.87+noise(i+144)*.34),.003);
        }
        m.plate({.217*(i-2),0,.226},{.213,1.072,.049},tone(pine,.83+noise(i+33)*.33),.004);
    }
    for(double k:{-1.,1.}){
        for(double j:{-1.,1.}){
            m.plate({.581*k,.534*j,0},{.097,.112,.567},walnut,.011);
            for(double h:{-.188,.179})m.bolt({.628*k,.535*j,h},X*k,.016,dark);
        }
        m.plate({.567*k,0,.238},{.093,1.103,.083},walnut,.009);
        m.bar({-.596,.53*k,-.22},{.574,.53*k,.23},.077,.079,oak);
        m.plate({.355*k,0,.254},{.057,1.171,.019},tone(iron,1.21));
        for(double j:{-1.,1.})m.plate({.355*k,.571*j,0},{.057,.02,.51},tone(iron,1.21));
    }
    m.type("UP",{0,0,.252},Y,X,.142,dark);
}
void barrel(Mill& m,V p,double scale){
    auto a=m.offset(p,{},scale);
    a.lathe({},Z,{{0,0},{0,.319},{.05,.33},{.22,.33},{.25,.344},{.26,.339},{.27,.33},
        {.74,.33},{.75,.344},{.76,.344},{.77,.33},{.99,.332},{1,.334},{1,0}},teal,24);
    for(double z:{.017,.986})a.ring(Z*z,Z,.331,.014,steel,20);
    a.tube(Z+X*.16,Z*1.032+X*.16,.062,bronze,10);
    a.plate({-.323,0,.49},{.02,.18,.174},peel);
    a.text("06",{-.335,0,.49},.071,dark);
}
void tank(Mill& m,V p){
    auto a=m.offset(p);
    a.lathe({},Z*3.23,{{0,.61},{.058,.64},{.064,.629},{.846,.63},{.929,.604},{.988,.38},{1,.171}},
        {0x91b0a2,Finish::Paint},22);
    for(double z:{.57,2.571,2.866})a.ring(Z*z,Z,.633,.023,bronze,23);
    a.tube(Z*3.13,Z*3.32,.36,steel,16);
    for(int i=0;i<10;++i)a.bolt(Z*3.32+X.spun(i*pi*.2)*.298,Z,.027,iron);
    pipeRack(a,Z*3.32,Z*5.86,.113,iron,5);
    a.tube({-.53,0,1.76},{-.72,0,1.76},.236,iron,16);
    a.tube({-.715,0,1.76},{-.73,0,1.76},.195,{0x54835c,Finish::Glow},17);
    a.ring({-.734,0,1.76},X,.21,.022,brass,24);
    for(int k:{-1,1})pipeRack(a,{-.51,k*.437,.086},{-.51,k*.437,3.045},.032,copper,4);
    label(a,{-.626,0,1.21},"COOLANT",.071,cream);
}
}
void turbines(Mill& m){
    pedal(m,{3.461,-1.306,1.074},Rig::Blower,"TEST");
    deck(m,-1.95,6.54,9.829,0);deck(m,10.12,15.92,9.83,0);
    overhead(m,fanBridge);
    m.plate({8.319,0,-3.14},{3.591,9.77,.07},{0x245461,Finish::Water});
    for(double k:{-1.,1.}){
        V p{4.82,k*3.947,1.869};
        m.plate(p,{1.8,1.639,3.62},petrol,.087);
        m.stripe(p-X*.905,-Y,Z,1.54,.209,hazard,.262);
        // Radial duct with a taper, fan vanes and a safety grille in front.
        V root{4.82,k*3.211,1.997};
        m.tube(root+Y*k*.61,root,.878,dark,32);
        for(double depth:{.018,.227})m.ring(root-Y*k*depth,Y,.837,.066,steel,36);
        V axle=root-Y*k*.126;
        auto rotor=m.newPart("Extraction turbine",[axle,k](const Cue& c){
            const auto& mech=c.play.mech(Rig::Blower);
            return about(axle,Y,k*(c.play.safe(Rig::Blower)?mech.travel*.19:
                c.calm?.08:c.t*1.34+mech.travel*8.3));
        });
        for(int i=0;i<11;++i){
            auto blade=rotor.offset(axle,spin(Y,i*2.*pi/11.));
            blade.cloth(5,4,.196,.645,steel,[](double u,double v){
                return V{(u-.23)*(.103+.224*v)-.138*v*v,.158*(u-.51)*(.99-.52*v),.158+.631*v};
            });
        }
        m.tube(axle,axle-Y*k*.171,.184,red,25);
        for(int i=0;i<12;++i){
            V out=spin(Y,i*pi/6).turn(Z);
            V face=root-Y*k*.251;
            m.tube(face+out*.178,face+out*.811,.012,steel,7);
            m.bolt(face+out*.844,-Y*k,.014,brass);
        }
        for(int i=0;i<3;++i)m.ring(root-Y*k*.259,Y,.309+i*.19,.008,zinc,24);
        m.tube(p-Z*1.99,p+Z*1.893,.923,dark,16);
        pipeRack(m,{4.82,k*3.947,3.59},{4.82,k*3.947,6.37},.686,iron,3);
        bulletLamp(m,{3.85,k*3.87,2.62},ember);
        m.light({4.95,k*2.05,1.14},0x8fbeff,233.,5.49);
    }
    for(int i=0;i<(m.detail?17:6);++i){
        auto loose=m.newPart("Draught",[i](const Cue& c){
            double q=c.calm?noise(i):std::fmod(noise(91+i)+.497*c.t,1.);
            V at{7.94-q*3.26,(i%2?1.:-1.)*(.48+q*2.441),1.931+.44*std::sin(pi*2*q+i)};
            if(c.play.safe(Rig::Blower))at={5.83+noise(i+45)*.56,noise(i+4)*5.-2.5,.022};
            return Transform{at,spin((Y+Z).unit(),c.play.safe(Rig::Blower)?0.:q*pi*3.1),
                c.play.safe(Rig::Blower)?.74:peak(q,1.)};
        },false);
        loose.plate({},{.213,.131,.003},sheet);
    }
}
void cistern(Mill& m){
    ballTray(m,Room::Flood,supplyTable+Z*.728);cart(m,Room::Flood);watchman(m,Camera::Coolant);
    print(m,{1.01,3.34,1.082},false);
    for(int i=0;i<3;++i)tank(m,{5.228+i*2.697,-4.219,0});
    for(int i=0;i<4;++i){
        auto a=m.newPart("Rising packing case",[i](const Cue& c){
            double q=c.play.clock.water;
            return Transform{crates(i,q),spin(Y,q*(c.calm?0.:.027*std::sin(c.t*2.78+i))),
                ramp(q,.035,.112)};
        });
        box(a);
        // Flush covers are used before the cases float. They never obstruct the dry walkway.
        auto hatch=m.newPart("Floating well",[i](const Cue& c){
            return about(crates(i,0).flat()-X*.631,Y,-1.714*ramp(c.play.clock.water,.017,.073));
        });
        hatch.plate(crates(i,0).flat()+Z*.008,{1.253,1.202,.021},tone(teal,1.28));
        for(double k:{-1.,1.})hatch.plate(crates(i,0).flat()+V{0,k*.533,.022},{1.252,.036,.012},hazard);
    }
    // Fixed divider is a physical projectile obstacle.
    V ctr{7.63,0,1.24};
    m.plate(ctr,{.319,4.023,2.48},tone(iron,1.1),.011);
    for(double k:{-1.,1.}){
        m.plate(ctr+X*.159*k,{.021,3.721,2.222},{0x78a59a,Finish::Tile});
        m.plate(ctr+Y*1.955*k,{.356,.108,2.52},bronze,.014);
    }
    m.stripe(ctr+V{-.176,0,1.052},Y,Z,3.776,.103,hazard,.251);
    label(m,ctr-X*.185,"LOB OVER",.174,cream);
    for(double k:{-1.,1.})pipeRack(m,{6.852,3.644+k*.472,.018},{6.852,3.644+k*.472,5.134},.128,iron,5);
    V drain{6.56,2.975,2.251};
    m.tube(drain+X*.452,drain-X*.054,.061,brass,13);
    auto tapHead=m.newPart("Sluice wheel",[drain](const Cue& c){
        return about(drain,X,c.p().drained?pi*.73:0.);
    });
    wheel(tapHead,drain,-X,.307,red);
    label(m,drain+V{.124,.165,.468},"DRAIN",.108,cream);
    V lever{10.46,2.64,1.067};
    m.plate({10.689,2.64,.831},{.271,.521,1.662},petrol,.012);
    pedal(m,lever,Rig::Inlet,"HATCH",false);
    for(int i=0;i<3;++i)barrel(m,{9.42+i*.742,4.367,0},.89);
    pipeRack(m,{2.087,4.,.002},{2.087,4.,5.446},.302,bronze,6);
    m.line({{2.087,4.,1.6},{2.087,2.478,1.6},{1.83,2.478,1.6}},.128,bronze,13);
    auto wheelHead=m.newPart("Intake spindle",[](const Cue& c){
        return about({1.83,2.478,1.6},X,c.play.mech(Rig::Inlet).travel*2.13);
    });
    wheel(wheelHead,{1.83,2.478,1.6},-X,.279,red);
    auto pool=m.newPart("Dye bath",[](const Cue& c){
        return Transform{Z*(1.172*c.play.clock.water-.04)};
    },false);
    pool.cloth(67,43,15.2,9.6,{0x37a669,Finish::Water},[](double u,double v){
        return V{u*15.2-1.754,9.6*(v-.5),.013*std::sin(u*41+v*42)+.011*std::cos(v*73-u*19)};});
    for(int i=0;i<42;++i){
        double x=noise(i+92)*12.67,y=8.64*noise(i+61)-4.32;
        pool.ring({x,y,.019},Z,.042+.215*noise(i+81),.006,{0xd1f4a9,Finish::Foam},13,0,2.+noise(i+37));
    }
    auto flood=m.newPart("Coolant spill",[](const Cue& c){return hide(!c.play.clock.flood);},false);
    for(int j=0;j<3;++j){
        V p{5.228+j*2.697,-4.219,1.76};
        flood.bend(p-Y*(-.685),p+Y*1.98,p+V{0,2.486,.0}-Z*1.76,.096,{0x55d68c,Finish::Water},15);
        flood.light(p+Y*1.45,0x55ee81,135.,3.31);
    }
}
}
