#include "BTETesting.h"
namespace bte::art::testhall {
void arc(Mill& m,V a,V b,double radius,unsigned seed){
    std::vector<V> pts{a};auto d=along(b-a);double len=distance(a,b);
    for(int j=1;j<13;++j){
        double step=double(j)/13.;
        V p=blend(a,b,step)+
            (d.x*(noise(seed+3*j)-.5)+d.y*(noise(seed+7*j+13)-.5))*(len*.18*peak(step,1.));
        if(j==7||j==4){
            V end=p+(b-a)*.129+d.y*(len*.142);
            m.line({p,blend(p,end,.51)+d.x*(len*.041),end},radius*.51,cold,5);
        }
        pts.push_back(p);
    }
    pts.push_back(b);m.line(pts,radius,cold,6);
}
void sparks(Mill& m,V p,double age,double spread,int count){
    for(int i=0;i<count;++i){
        double t=std::fmod(age+noise(573+i),1.);
        V d=V{(noise(i+91)-.5)*2.1,(noise(i+47)-.5)*2.05,.61+noise(i*7)*1.18}*spread;
        V end=p+d*t-Z*(3.7*t*t);
        if(end.z>-.03)m.tube(end,end-(d-Z*(7.4*t))*.027,.007,(i%3)?warm:ember,4);
    }
}
void generators(Mill& m){
    deck(m,-2.,3.47,9.661,0.);deck(m,10.357,15.58,9.661,0.);
    for(auto bar:powerBars)overhead(m,bar);
    for(double x:{4.683,9.348}){
        for(double k:{-1.,1.}){
            V p{x,k*4.12,-2.93};
            m.tube(p,p+Z*5.07,.107,iron,18);
            for(int j=0;j<17;++j){
                V base=p+Z*(.29+j*.259);
                m.cone(base,base+Z*.127,.344,.269,j%3?black:bronze,16);
                m.tube(base+Z*.104,base+Z*.133,.279,{0x465da2,Finish::Lacquer},14);
            }
            m.orb(p+Z*5.09,.247,steel,18);
            m.ring(p+Z*5.09,Z,.289,.028,cold,15);
            m.light(p+Z*4.96-Y*k*.32,0x4584fd,289.,5.58);
        }
    }
    m.plate({6.85,0,-.763},{7.11,9.788,.131},{0x244e6e,Finish::Water});
    for(int j=-4;j<=4;++j){
        m.tube({3.,double(j),-.56},{11.,double(j),-.56},.066,steel);
        for(double x:{3.79,10.15})m.tube({x,double(j),-.563},{x,double(j),-.381},.045,cold);
    }
    pipeRack(m,{6.96,-4.92,-.281},{6.96,4.92,-.281},.153,iron,9);
    for(double x:{6.04,7.89})pipeRack(m,{x,-4.92,-.234},{x,4.92,-.234},.061,steel,11);
    auto trolley=m.newPart("Live traverse",[](const Cue& c){return Transform{Y*platformY(c.play)};});
    V platform{6.957,0,.142};
    trolley.plate(platform,{2.22,2.04,.236},teal,.024);
    for(int j=0;j<13;++j)trolley.plate(platform+V{0,.127*(j-6),.119},{1.986,.08,.013},iron);
    for(double k:{-1.,1.}){
        trolley.stripe(platform+Y*(k*.922)+Z*.124,X,Y,2.191,.15,hazard,.21);
        trolley.plate(platform+X*k*.909-Z*.167,{.17,1.878,.232},dark);
        for(double j:{-1.,1.}){
            V wheelAt=platform+V{k*.909,j*.819,-.199};
            trolley.tube(wheelAt-X*.058,wheelAt+X*.058,.138,bronze,14);
        }
    }
    auto light=trolley.newPart("Shoes locked",[](const Cue& c){return hide(!c.play.safe(Rig::Platform));},false);
    light.plate(platform-X*1.117,{.012,1.831,.058},mint);
}
namespace {
void kiln(Mill& m,V anchor,double radius){
    V p=anchor;double r=radius;
    m.tube(p,p+X*.824,r*1.196,bronze,28);
    m.tube(p-X*.03,p+X*.379,r*1.09,iron,28);
    m.tube(p-X*.04,p-X*.028,.92*r,ember,29);
    for(int j=0;j<8;++j)m.ring(p-X*.047,X,r*(.051+j*.093),.024*r,warm,29);
    m.ring(p-X*.051,X,r,.092*r,copper,32);
    for(int i=0;i<14;++i)m.bolt(p+spin(X,i*pi/7.).turn(Z)*r-X*.146,-X,.046,brass);
    for(double k:{-1.,1.}){
        auto baffle=m.newPart("Fire shutters",[k](const Cue& c){
            double closing=c.play.safe(Rig::Burner)?1.:.134;
            return Transform{Y*(-k*.782*closing)};
        });
        baffle.plate(p+V{-.209,1.237*k,0},{.074,r*.927,r*1.826},dark,.036);
        baffle.plate(p+V{-.254,1.237*k,0},{.033,r*.73,r*1.581},iron,.012);
        for(int j=-2;j<=2;++j)baffle.plate(p+V{-.274,1.237*k,j*.272},{.017,r*.568,.064},black);
    }
    auto heat=m.newPart("Kiln heat",[](const Cue& c){return hide(c.play.safe(Rig::Burner));},false);
    heat.light(p-X*.91,0xff6528,902.,6.21,{-1.,-.51,.017},54.);
}
}
void hearth(Mill& m){
    // Rollers and top run move towards the entry if the release ratchet is free.
    m.plate({7.991,-2.164,.005},{7.278,2.709,.005},black);
    for(int j=0;j<27;++j){
        V p{4.449+j*.27,-2.15,-.058};
        m.tube(p-Y*1.335,p+Y*1.335,.075,tone(zinc,.68+.23*noise(314+j)),14);
    }
    auto belt=m.newPart("Reverse conveyor",[](const Cue& c){
        auto& lever=c.play.mech(Rig::Belt);
        double q=lever.travel>.81?std::fmod(c.t*1.32,.81):lever.travel*.094;
        return Transform{-X*q};
    });
    for(int i=0;i<9;++i){
        V centre{5.132+i*.81,-2.156,.024};
        for(double k:{-1.,1.}){
            belt.bar(centre,centre+V{.232,k*.591,0},.039,.021,hazard);
            belt.plate(centre+Y*(k*1.224),{.294,.14,.031},bronze);
        }
    }
    for(int i=0;i<3;++i){
        V p{8.664+i*1.421,1.63,1.14};
        m.plate(p,{1.395,4.413,2.28},tone(iron,.85+.17*i),.069);
        m.plate(p-Y*2.227,{1.292,.101,2.162},bronze,.052);
        for(int j=0;j<9;++j)m.plate(p+V{0,-2.283,.147*j-.64},{1.06,.043,.091},dark,.012);
        pipeRack(m,p+Z*1.131,p+Z*5.22,.432,iron,5);
        m.tube(p+Z*1.107,p+Z*1.317,.581,bronze,16);
        for(double k:{-.45,.45})pipeRack(m,p+V{k,-2.103,1.11},p+V{k,-2.103,4.571},.073,copper,5);
        V cap=p+V{0,-2.314,.819};m.tube(cap,cap-Y*.071,.119,ember);
        m.light(cap-Y*.209,0xf87833,121.,2.773);
    }
    kiln(m,{8.165,1.221,1.294},.997);
    V at=furnaceEscape;
    m.plate(at+V{.277,-.706,.534},{1.73,.338,3.371},iron,.028);
    m.plate(at+V{.233,-.531,.432},{1.472,.051,2.735},teal,.018);
    m.type("SERVICE",at+V{.214,-.489,1.422},X,Z,.129,cream);
    m.line({at+X*.226-Z*.936,at+X*.226,at+X*.125},.063,bronze);
    auto roller=m.newPart("Service hatch wheel",[](const Cue& c){
        return about(furnaceEscape,X,c.play.clock.hop?1.633:0.);
    });
    wheel(roller,at,-X,.274,red);
    auto open=m.newPart("Maintenance interlock",[](const Cue& c){
        return hide(!c.play.clock.hop);
    },false);
    open.plate(at+V{.198,-.451,1.603},{1.344,.044,.034},mint);
    open.light(at+V{0,.027,.92},0x64ecaf,183.,2.97);
    for(double x:{1.74,4.82,12.291}){
        m.tube({x,4.308,.026},{x,4.308,3.19},.323,iron,17);
        pipeRack(m,{x,4.308,3.147},{x,4.308,5.63},.189,bronze,4);
        gauge(m,{x-.312,4.308,1.441},.138,.619);
    }
}
void cage(Mill& m){
    auto drop=m.newPart("Freight cage",[](const Cue& c){
        return Transform{-Z*c.play.clock.lift};
    });
    deck(drop,-1.978,4.11,9.72,0.);
    for(double k:{-1.,1.}){
        for(double x:{-1.37,3.787}){
            V p{x,k*4.416,0};
            drop.plate(p+Z*1.032,{.16,.16,2.064},iron,.014);
            drop.tube(p+Z*2.02,p+Z*12.741,.037,steel);
            drop.plate(p+Z*1.743,{.082,.192,.234},brass);
            m.tube(p+Z*5.268-Y*.126,p+Z*5.268+Y*.126,.317,dark,17);
        }
        for(double z:{.29,.817,1.183})drop.tube({-1.43,k*4.417,z},{3.78,k*4.417,z},.043,z>.97?hazard:iron);
        m.plate({6.47,k*4.869,-5.42},{17.,.202,11.3},{0x54352c,Finish::Brick});
        for(int j=0;j<6;++j){
            m.plate({6.52,k*4.682,-1.116-j*1.68},{16.,.161,.23},iron);
            bulletLamp(m,{6.747,k*4.527,-.93-1.68*j},j%2?warm:ember);
        }
        pipeRack(m,{5.52,k*4.073,-10.115},{5.52,k*4.073,6.164},.191,iron,8);
        m.light({6.39,k*3.618,-2.089},k>0?0xbf5f2e:0x427dd9,524.,7.129);
    }
    V p{1.79,1.18,1.432};
    drop.plate(p+V{.23,0,-.691},{.171,.221,1.492},petrol,.021);
    brassFrame(drop,p+X*.158,{.232,.51,.564},teal);
    tap(drop,p,.123,red);label(drop,p+Z*.207,"LIFT",.062,cream);
    for(auto at:liftBars)overhead(m,at);
    auto beam=m.offset(Y*.311);
    deck(beam,5.513,7.679,3.92,2.6);
    V shelf=rescueSpool-Z*.128;
    m.tube(V{shelf.x,shelf.y,2.594},shelf,.056,iron,12);
    m.plate(shelf-Z*.028,{.364,.351,.056},teal,.013);
    supply(m,shelf);label(m,shelf+V{-.192,0,-.039},"LOOPS",.056,cream);
    deck(m,10.83,15.92,9.65,0.);
    m.plate({6.37,0,-9.322},{16.432,9.839,.441},black);
    for(int i=0;i<16;++i){
        m.tube({-.67+i*.904,-4.69,-7.81},{-.67+i*.904,4.69,-7.81},.03,bronze,6);
        m.tube({-1.76,(i-7.5)*.62,-7.824},{13.997,(i-7.5)*.62,-7.824},.028,bronze,6);
    }
    m.plate({-1.882,0,-5.422},{.347,9.83,11.123},dark);
    m.plate({13.723,0,-5.422},{.347,9.83,11.123},dark);
    m.light({6.52,.39,4.983},0xffc481,325.,5.879,{-.05,.08,-1.},59.,true);
}
}
