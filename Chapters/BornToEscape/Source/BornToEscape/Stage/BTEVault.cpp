#include "BTEStage.h"
namespace bte::art {
void pipeRack(Mill& m,V a,V b,double r,Ink color,int brackets){
    V d=(b-a).unit();m.tube(a,b,r,color,m.detail?14:7);
    auto axes=along(d);
    for(int i=0;i<brackets;++i){
        V at=blend(a,b,(i+.5)/brackets);
        m.tube(at-d*r*.43,at+d*r*.43,r*1.22,iron,12);
        m.tube(at-d*r*.19,at+d*r*.19,r*1.32,bronze,12);
        if(m.detail&&r>.135)for(int j=0;j<8;++j){
            double t=j*pi*.25;m.bolt(at+d*r*.203+(axes.x*std::cos(t)+axes.y*std::sin(t))*r*1.14,d,r*.075,brass);
        }
    }
}
void pump(Mill& m,V p,double size,Ink paint){
    auto a=m.offset(p,{},size);
    a.plate({0,0,.081},{1.153,1.112,.162},iron,.043);
    a.lathe(Z*.161,Z*1.96,{{0,0},{0,.493},{.07,.493},{.12,.402},{.77,.402},{.86,.433},
        {.89,.433},{.9,.401},{.944,.369},{.986,.271},{1,.14},{1,0}},paint,22);
    for(double h:{.305,.442,1.56,1.716})a.ring(Z*h,Z,.414,.022,copper,20);
    a.tube(Z*1.872,Z*2.56,.127,iron,12);
    a.bend(Z*2.56,Z*2.79,Z*2.79+Y*.29,.127,iron);
    a.tube(Z*2.79+Y*.286,Z*2.79+Y*.54,.128,iron);
    a.tube({-.197,0,.741},{-.51,0,.741},.094,bronze);
    wheel(a,{-.543,0,.741},-X,.194,red);
    gauge(a,{-.437,0,1.263},.146,.343);
    for(double k:{-1.,1.}){
        V x={-.373,k*.273,0};
        pipeRack(a,x+Z*.28,x+Z*1.722,.036,brass,4);
    }
    label(a,{-.422,0,1.016},"V 06",.063,cream);
}
namespace {
void arch(Mill& m,double w,double h){
    // Face normal on this assembly is -X.
    Ink pane{0x476c80,Finish::Frost};double rise=w*.5;
    m.plate({.029,0,h*.5},{.046,w,h},pane);
    for(int k=0;k<20;++k){
        double a=pi*k/20.,b=pi*(k+1)/20.;
        m.tri({.011,0,h},{.011,rise*std::cos(b),h+rise*std::sin(b)},
                {.011,rise*std::cos(a),h+rise*std::sin(a)},pane);
    }
    m.ring({0,0,h},X,rise,.062,iron,27,0.,pi);
    m.ring({-.014,0,h},X,rise+.094,.055,bronze,28,0.,pi);
    for(int j=-4;j<=4;++j){
        double y=rise*j/4.;
        m.tube({-.022,y,0},{-.022,y,h+std::sqrt(std::max(0.,rise*rise-y*y))},
                j%4?.018:.045,iron,7);
    }
    for(double z=.0;z<=h+rise;z+=.344){
        double len=z<=h?rise:std::sqrt(std::max(0.,rise*rise-(z-h)*(z-h)));
        m.plate({-.038,0,z},{.029,2*len,.027},dark);
    }
    m.plate({-.067,0,.003},{.227,w+.275,.126},zinc,.006);
    m.plate({-.046,0,h},{.068,w+.1,.075},iron);
    if(m.detail)for(int i=0;i<32;++i){
        V pos{-.007,w*(noise(31+i)-.5)*.99,.46+(h-.5)*noise(81+i)};
        m.tube(pos,pos-Z*(.043+.15*noise(i+251)),.0021,tone(cold,.76),4);
    }
}
void bay(Mill& m,int number,Ink accent){
    Ink brick{0x754e3e,Finish::Brick};Ink tile{0xa6b5a3,Finish::Tile};
    m.plate({.132,0,3.05},{.226,3.8,6.2},brick);
    m.plate({.008,0,.86},{.112,3.8,1.72},tile);
    m.plate({-.045,0,1.741},{.08,3.8,.25},accent);
    m.plate({-.08,0,.142},{.12,3.8,.28},dark);
    for(double z:{.352,1.62,1.891})m.plate({-.06,0,z},{.104,3.82,.038},bronze);
    m.plate({-.187,1.77,3.16},{.227,.214,6.34},iron);
    m.plate({-.312,1.77,3.16},{.052,.35,6.34},iron);
    if(m.detail)for(int i=0;i<9;++i){
        double z=.39+i*.66;m.bolt({-.338,1.77,z},-X,.025,zinc);
    }
    auto window=m.offset({-.014,0,2.006});
    arch(window,2.34,2.298);
    pipeRack(m,{-.146,-1.439,.212},{-.146,-1.439,5.984},.082,number%2?copper:iron,3);
    pipeRack(m,{-.131,-1.58,.212},{-.131,-1.58,5.984},.032,brass,3);
    if(number%2){
        m.plate({-.154,1.33,2.054},{.201,.076,.32},bronze);
        bulletLamp(m,{-.25,1.33,2.2},ember);
    }
}
void operationDoor(Mill& m,Room r,Ink accent){
    for(double k:{-1.,1.}){
        V q{gate,k*3.242,3.1};
        m.plate(q,{.42,3.472,6.2},{0x705041,Finish::Brick});
        m.plate({gate-.21,k*3.23,.868},{.091,3.426,1.736},{0x99aaa3,Finish::Tile});
        m.plate({gate-.225,k*3.23,1.797},{.13,3.433,.198},accent);
        m.plate({gate-.219,k*1.52,1.666},{.26,.202,3.332},dark,.023);
        m.plate({gate-.361,k*1.52,1.666},{.043,.041,3.31},bronze);
        pipeRack(m,{gate-.384,k*2.517,.12},{gate-.384,k*2.517,6.12},.088,iron,4);
        for(int i=0;i<3;++i)pipeRack(m,{gate-.302,k*(2.76+i*.147),.064},{gate-.302,k*(2.76+i*.147),6.2},.035,i?copper:iron,3);
        brassFrame(m,{gate-.464,k*2.552,1.404},{.253,.414,.646},iron);
        tap(m,{gate-.623,k*2.55,1.517},.059,red);
        bulletLamp(m,{gate-.421,k*1.954,2.731},ember);
    }
    m.plate({gate,0,4.736},{.422,3.04,2.961},{0x6d4f46,Finish::Brick});
    m.plate({gate-.237,0,3.32},{.292,3.3,.197},iron,.019);
    auto door=m.newPart("Counterweighted door",[](const Cue& c){
        return Transform{Z*(3.4*ease(c.play.clock.door))};
    });
    for(int k:{-1,1}){
        auto leaf=door.offset({gate,k*.742,0});
        leaf.plate({0,0,1.65},{.2,1.472,3.3},accent,.018);
        for(double z:{.692,2.4})brassFrame(leaf,{-.107,0,z},{.044,1.172,1.094},z>1.?milky:accent);
        for(int j=-3;j<=3;++j){
            leaf.plate({-.147,j*.148,2.4},{.02,.018,1.05},iron);
            leaf.plate({-.147,0,2.4+j*.139},{.02,1.134,.018},iron);
        }
        leaf.plate({-.158,0,1.392},{.117,1.252,.092},zinc,.022);
        leaf.plate({-.136,-k*.62,1.322},{.072,.105,.451},bronze,.013);
        leaf.stripe({-.149,0,.294},-Y,Z,1.072,.149,hazard,.174);
    }
    m.plate({gate-.282,0,3.68},{.197,1.86,.191},dark,.019);
    m.plate({gate-.389,0,3.677},{.025,1.49,.073},cold);
    auto green=m.newPart("Exit open",[](const Cue& c){return hide(c.play.clock.door<.1);},false);
    green.plate({gate-.407,0,3.677},{.021,1.49,.078},mint);
    green.light({gate-.714,0,3.448},0x4cf1c1,91.,3.74);
    constexpr const char* targets[]={"WORKSHOP","PRESS","GRID","TURBINE","COOLANT",
                                    "HIGH VOLTAGE","FURNACE","LIFT","ARCHIVE","RETRIEVAL"};
    const auto target=targets[index(r)];
    m.plate({gate-.361,0,4.052},{.111,2.915,.423},teal,.031);
    m.text(target,{gate-.423,0,4.05},.236,cream,.884);
    // Use a two-metre transfer lock, then a view into the next works.
    // The controller takes ownership of the next stage at the first sill.
    auto sill=m.offset({gate+.025,0,0});
    for(double k:{-1.,1.}){
        sill.plate({1.937,k*1.58,1.721},{4.02,.15,3.445},iron);
        sill.plate({1.961,k*1.448,.663},{3.96,.08,1.31},accent);
        sill.tube({.112,k*1.371,1.043},{3.935,k*1.371,1.043},.036,brass,9);
        for(int j=0;j<4;++j){
            double x=.387+1.041*j;
            sill.plate({x,k*1.486,2.276},{.196,.162,1.892},zinc);
            sill.plate({x,k*1.391,2.243},{.072,.039,1.34},j==1?mint:cream);
            sill.tube({x,k*1.453,1.043},{x,k*1.36,1.043},.043,copper,10);
            sill.plate({.654+j*.89,k*1.152,.017},{.777,.062,.019},warm);
        }
    }
    sill.plate({2.081,0,-.049},{4.233,3.09,.105},wet);
    sill.plate({2.084,0,3.38},{4.228,3.24,.107},dark);
    for(int i=0;i<2;++i){
        V here{.631+1.463*i,0,.021};
        for(double k:{-1.,1.})sill.bar(here-X*.236+Y*(.36*k),here,.066,.009,mint);
        sill.plate({here.x,0,3.284},{.214,2.132,.051},white);
    }
    // Offset the next door and give each level its own mechanical silhouette.
    sill.plate({5.47,0,1.651},{3.04,6.172,3.482},tone(accent,.46));
    sill.plate({3.869,0,1.7},{.083,2.871,3.36},iron,.031);
    for(int i=0;i<2;++i){
        V leaf{3.809,i?.688:-.688,1.601};
        sill.plate(leaf,{.093,1.281,3.154},accent,.01);
        brassFrame(sill,leaf+V{-.051,0,.823},{.042,1.088,1.034},tone(milky,.519+.032*index(r)));
        for(int j=0;j<7;++j)sill.plate(leaf+V{-.091,-.417+.14*j,.832},{.017,.021,1.022},dark);
        sill.stripe(leaf-X*.081-Z*.664,Y,Z,1.13,.178,hazard,.154);
    }
    sill.plate({3.689,0,1.324},{.123,2.131,.577},dark,.017);
    sill.text(">"+std::string(target)+">",{3.611,0,1.331},.146,white,.873);
    sill.light({1.761,0,2.763},0x91eece,149.,3.493);
    label(m,{gate-.216,-2.37,3.532},"L / "+std::to_string(index(r)+1),.15,cream);
}
}
void architecture(Mill& m,Room r){
    constexpr Ink paint[]={{0x23514c},{0x173e47},{0x834830},{0x323f45},{0x2b4946},
         {0x1c5754},{0x304b5f},{0x81432d},{0x5f5a43},{0x4e5852},{0x512c2d}};
    Ink accent=paint[index(r)];
    if(r!=Room::Current&&r!=Room::Fan&&r!=Room::Lift){
        for(int i=0;i<12;++i)for(int j=-4;j<4;++j){
            V p{-1.022+i*1.46,.606+j*1.212,-.084};
            auto tile=tone(wet,.854+noise(i*97+j+5)*.228);
            m.plate(p,{1.455,1.205,.168},tile,.006);
            if(m.detail&&i%2==0)for(int k:{-1,1})m.tube(p+V{.649,.553*k,.084},p+V{.649,.553*k,.086},.016,iron,6);
        }
        for(double k:{-1.,1.}){
            for(int i=0;i<13;++i)m.plate({-.8+i*1.143,k*2.323,.003},{.89,.049,.004},tone(hazard,.79));
            m.plate({5.74,k*3.195,.003},{14.785,.204,.005},dark);
            for(int i=0;i<146;++i)m.plate({-1.47+i*.099,k*3.195,.009},{.043,.197,.01},iron);
        }
    }
    for(int k:{-1,1}){
        for(int i=0;i<4;++i){
            auto panel=m.offset({.225+3.79*i,4.91*k,0},spin(Z,k*.5*pi));
            bay(panel,i+k,accent);
        }
        pipeRack(m,{-1.75,k*4.45,5.47},{13.49,k*4.45,5.47},.181,iron,6);
        pipeRack(m,{-1.75,k*4.47,5.168},{13.49,k*4.47,5.168},.068,copper,7);
        if(m.detail)for(int i=0;i<3;++i){
            double a=.51+3.6*i;
            cable(m,{a,k*4.1,5.576},{a+3.97,k*4.185,5.675},.79+i*.16,black,.021);
        }
        m.light({5.83,k*4.289,4.186},0x84c9ff,610.,9.1,{.08,-k*1.,-.62},62.);
    }
    m.plate({-1.966,0,3.11},{.23,10.,6.22},{0x613a30,Finish::Brick});
    for(double k:{-1.,1.}){
        auto back=m.offset({-1.78,k*2.33,1.11},spin(Z,pi));
        arch(back,3.36,2.67);
    }
    for(int j=0;j<5;++j){
        double x=-1.57+j*3.76;
        if(r!=Room::Collector||x<3.5)m.plate({x,0,5.98},{.215,9.8,.211},iron);
        for(double k:{-1.,1.}){
            m.bar({x,k*4.55,4.18},{x,k*2.546,6.},{.108},.162,iron);
            m.tube({x,k*3.93,5.445},{x,k*3.93,6.},.049,bronze);
        }
    }
    if(r!=Room::Collector)m.plate({5.96,0,6.284},{16.98,10.,.211},dark);
    for(double x:{1.86,6.382,10.944}){
        if((r==Room::Collector||r==Room::Lift)&&x>3.)continue;
        if(r==Room::Current||r==Room::Fan)if(x>3.&&x<11.)continue;
        m.tube({x,0,4.68},{x,0,6.22},.017,black);
        keyLight(m,{x,0,4.527},.345,warm);
        m.tube({x,0,4.813},{x,0,4.988},.068,dark);
        m.light({x,0,4.31},0xffce94,545.,6.88,{0,0,-1},54.,x>5.&&x<7.);
    }
    if(r!=Room::Collector)operationDoor(m,r,accent);
    m.light({10.68,.23,3.22},0x86dce3,230.,5.7,{1.,0,-.48},53.);
    m.light({-.25,1.96,2.42},0xacdcff,164.,5.58);
}
}
