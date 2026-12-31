#include "BTEHarbour.h"
namespace bte::art::dock {
void trains(Mill& m,V start,double yaw,bool far){
    // Run behind the foreground play route. The viaduct and carriages are
    // independently grouped so neither the joins nor the lamps slide with it.
    auto arch=m.offset(start,spin(Z,yaw));
    for(int j=-7;j<9;++j){
        V p{j*8.417,0,0};
        arch.plate(p-Z*4.74,{1.089,4.612,9.48},masonry);
        arch.plate(p-Z*.423,{8.53,4.51,.85},soot);
        if(j==8)break;
        for(double k:{-1.,1.}){
            V origin=p+V{4.209,k*2.085,-4.03};
            for(int i=0;i<12;++i){
                V a=origin+spin(-Y,i*pi/12.).turn(X)*3.687;
                V b=origin+spin(-Y,(i+1)*pi/12.).turn(X)*3.687;
                arch.quad(a,b,{b.x,b.y,-.51},{a.x,a.y,-.51},masonry);
                arch.bar(a-Y*.19*k,b-Y*.19*k,.332,.166,wet);
            }
            arch.plate(p+V{0,k*.812,.083},{8.611,.146,.183},steel);
        }
    }
    auto railway=m.newPart("Calderwick stopping service",[start,yaw,far](const Cue& c){
        double x=std::fmod((c.calm?2.11:9.236)*c.t+88.,141.)-71.;
        return Transform{start+aim(yaw)*x,spin(Z,yaw),far?.93:1.};
    });
    for(int j=0;j<4;++j){
        V a{-10.46*j,0,.42};
        auto car=railway.offset(a);
        car.plate({0,0,1.972},{10.157,2.487,2.903},j?teal:petrol,.256);
        car.plate(Z*.712,{10.33,2.554,.332},iron,.063);
        car.plate(Z*3.431,{10.078,2.463,.133},dark,.04);
        for(double k:{-1.,1.}){
            car.plate({0,1.243*k,1.325},{10.073,.043,.121},hazard);
            for(int l=0;l<7;++l){
                V anchor{-4.272+l*1.421,k*1.253,2.391};
                car.plate(anchor,{1.109,.043,1.004},l==3?milky:tone(warm,.727),.017);
                car.plate(anchor+Y*k*.031,{.062,.077,1.137},dark);
                if(l%3==0){
                    car.orb(anchor+V{.274,.017*k,-.179},.121,black,7);
                    car.plate(anchor+V{.276,.021*k,-.357},{.336,.047,.342},dark);
                }
            }
            for(double x:{-4.042,-3.11,3.11,4.042})
                car.tube({x,k*.73,.24},{x,k*1.113,.24},.48,iron,10);
            if(!j){
                car.orb({5.12,.856*k,1.338},.176,warm,8);
                car.light({5.356,.825*k,1.36},0xffdf95,542.,11.4,{1.,0,-.16},17.);
            }
        }
    }
}
namespace {
void yard(Mill& m){
    m.plate({1.2,-8.382,-.144},{22.26,14.828,.281},wet);
    for(double s:{-1.,1.}){
        V a{2.17,-6.08,0};auto cage=m.offset(a);
        V top{0,s*2.331,3.345};
        for(double k:{-1.,1.}){
            cage.tube({1.088*k,2.331*s,0},top,.062,petrol,11);
            cage.tube({1.088*k,2.331*s,0},{1.084*k,2.331*s,.091},.153,bronze,10);
        }
        cage.tube({-1.09*.685,2.33*s,.98},{1.09*.685,2.33*s,.98},.049,red);
    }
    V centre{2.17,-6.08,3.345};
    m.tube(centre-Y*2.48,centre+Y*2.48,.073,petrol);
    for(int i:{-1,1}){
        V pivot=centre+Y*1.031*i;
        auto seat=m.newPart("Empty swing",[pivot,i](const Cue& c){
            return about(pivot,Y,(c.calm?.043:.354)*std::sin(1.93*c.t+.971*i));
        }).offset(pivot);
        for(double k:{-1.,1.}){
            seat.tube({0,.292*k,-.061},{0,.292*k,-2.742},.011,iron,7);
            if(m.detail==2)for(int j=0;j<37;++j)
                seat.ring({0,.292*k,-.092-j*.071},j%2?X:Y,.037,.0062,steel,7);
        }
        seat.plate({0,0,-2.732},{.262,.711,.068},i<0?red:petrol,.01);
    }
    auto lights=m.newPart("Sweeping the playground",[](const Cue& c){
        V origin{4.94,1.51,12.01};
        V to{2.35,-10.62+(c.calm?3.65:7.84*ramp(c.t,2.43,4.28)),.11};
        return Transform{origin,along(to-origin)};
    },false);
    search(lights,{},Z,2.198,15.71);
    V curb{2.77,-.889,0};
    for(int j=-14;j<=14;++j)m.bar(curb+X*(j*.547),curb+X*(j*.547)+Z*1.224,.039,.039,iron);
    for(double z:{.233,1.061})m.tube(curb-X*7.749+Z*z,curb+X*7.749+Z*z,.041,iron,7);
    auto factory=m.offset({5.481+4.264,-5.312,0});
    harbourBlock(factory,138,{8.31,9.77,13.41},true);
    auto shutter=m.offset({5.517,-4.35,.543});
    shutter.plate(Z*1.004,{.104,2.664,2.013},milky);
    for(double y:{-1.3,-.65,0.,.65,1.3})shutter.plate({-.059,y,1.003},{.046,.069,2.024},iron);
    for(int j=0;j<3;++j)shutter.bar({-.156,-1.36,.566+j*.732},{-.156,1.36,.356+j*.61},.213,.071,walnut);
    m.tube({5.681,-5.63,3.25},{4.927,-5.63,3.25},.046,iron,9);
    auto camera=m.newPart("Playground surveillance",[](const Cue& c){
        return about({4.914,-5.641,3.081},Z,.236*std::sin(c.t*1.77));
    }).offset({4.914,-5.641,3.081},spin(Y,-.34));
    camera.plate({},{.563,.247,.22},cream,.027);
    camera.tube({-.288,0,0},{-.364,0,0},.081,black);
    camera.orb({-.373,0,0},.037,ember);
    lampPost(m,{4.65,-2.414,0});
    m.egg({1.943,-7.31,.113},{.136,.127,.116},tone(red,.65));
    for(int j=0;j<61;++j){
        V a{5.61*noise(j+55)-.317,-3.-9.*noise(j+381),.006};
        m.egg(a,{.158+noise(j+99)*.476,.067+noise(j+441)*.161,.006},runnel,8,4);
    }
    steamPipe(m,{4.744,-8.367,0},iron);vapour(m,{4.744,-8.367,1.1},.39,211);
    V warning{4.833,-3.18,1.54};
    m.plate(warning,{.092,1.16,.688},cream,.014);
    m.tube(warning,warning-Z*1.537,.037,iron);
    m.text("PLAY AREA",warning+V{-.051,0,.134},.108,dark);
    m.text("CLOSED",warning+V{-.051,0,-.098},.159,red);
    auto lab=m.offset({5.545,5.411,0},spin(Z,.863),.57);hall(lab,23.47,14.,true);
}
void batteries(Mill& m,int scale){
    for(int j=0;j<5;++j)for(int k:{-1,1}){
        V root{j<2?4.51+j*21.21:184.84+(j-2)*24.72,(53.+noise(j+104)*27.)*k,-.89};
        smokestack(m,root,24.7+noise(j+65*k)*21.,16+j,j%2==0);
        if(j%3==1){
            V foot=root+V{9.97,-11.643,0};
            m.lathe(foot,foot+Z*23.,{{0,7.62},{.19,6.1},{.34,4.9},{.68,4.035},
                {.86,4.079},{1,4.371},{1,4.021},{.94,3.963}},wet,24);
            for(int i=0;i<6;++i)m.orb(foot+aim(i*pi/3.)*4.169+Z*23.315,.131,ember,7);
            vapour(m,foot+Z*22.933,3.01,j+183);
        }
    }
    for(int i=0;i<scale*8;++i){
        double y=(i%2?1.:-1.)*(14.8+17.341*double((i/2)%3));
        double x=-22.+double(i/6)*15.37;
        if(x>32.||(x<2.5&&y<0)||(x>2.5&&x<28.&&y>0))continue;
        auto side=m.offset({x,y,0},spin(Z,.5*pi*(i%4)));
        harbourBlock(side,25+i,{8.+3.4*noise(i),9.+noise(i+37)*3.81,
                     5.61+noise(i+151)*14.36},false);
    }
}
}
}
namespace bte::art {
void skyline(Mill& m,int radius){
    using namespace dock;
    yard(m);
    batteries(m,radius);
    // The broadcast and the player both use the bridge at the same world
    // origin. Keep its full 126 m span, piers and approach clear of land.
    nightEstuary(m);
    for(int sign:{-1,1}){
        for(int j=0;j<4;++j){
            if(sign==-1||j>1)cranes(m,{43.34,sign*(23.74+j*21.),-.167},14.4,j*.41-.31,9.762+j*1.618);
            if(j>0)cranes(m,{177.96,sign*(21.38+j*21.),-.179},9.431,2.514+j*.417,10.693);
        }
    }
    trains(m,{37.21,0,8.75},pi*.5,true);
    auto lab=m.offset({180.15,6.22,-.029},spin(Z,-.07));hall(lab,58.54,26.36,false);
    for(int j=0;j<12;++j){
        auto b=m.offset({184.+double(j%2)*11.34,(j%2?-1.:1.)*(39.4+12.8*(j/2)),0});
        harbourBlock(b,40+j,{10.,9.1,9.3+noise(j+18)*20.44},false);
    }
    for(int k=0;k<5;++k){
        V p{185.93+noise(k+401)*29.,k%2?42.+k*4.11:-31.-k*7.36,17.91};
        auto rotating=m.newPart("Factory searchlights",[p,k](const Cue& c){
            return about(p,Z,.427*std::sin(c.t*.694+k*1.37));
        },false);
        search(rotating,p,{-.43+.36*noise(k),k%2?.271:-.239,1.},2.37,42.2);
        m.tube(p-Z*18.,p,.676,soot,8);
        m.ring(p-Z*.137,Z,.68,.084,bronze,12);
    }
    chopper(m,{83.71,34.71,26.71},6.82,2);
    chopper(m,{153.81,-21.91,33.7},13.53,4);
    squall(m,{49.,23.,17.},39.,32.,26.,487);
}
void distantCity(Mill& m){
    using namespace dock;
    for(int s:{-1,1}){
        double x=s>0?63.92:-36.85;
        m.plate({x+11.74*s,0,-2.81},{32.43,277.,4.512},wet);
        for(int k=-7;k<=7;++k){
            auto b=m.offset({x+2.314*s,k*11.723,-1.13},spin(Z,s>0?0.:pi));
            harbourBlock(b,160+k+s,{10.58,10.84,10.97+noise(k+233)*11.83},false);
            if(k%2)smokestack(m,{x,k*11.723+4.82,9.414},17.75+noise(k+33)*21.1,41+k,false);
        }
    }
    auto building=m.offset({52.36,1.51,0});hall(building,29.4,18.129,false);
    cranes(m,{-26.89,-36.47,-1.296},9.68,.43,14.31);
}
}
