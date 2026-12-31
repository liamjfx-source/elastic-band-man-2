#include "BTECast.h"
namespace bte::art {
namespace {
constexpr Ink verdigris{0x29615b,Finish::Paint},curb{0x696960,Finish::Slate};
void suspensionTower(Mill& m){
    // A riveted wrought iron arch. The two built-up legs carry the main chains.
    for(int k:{-1,1}){
        V foot{0,6.12*k,0};
        m.plate(foot-Z*2.068,{2.693,2.763,4.34},curb,.084);
        for(int i=0;i<6;++i)
            m.plate(foot+Z*(.29-.512*i),{2.728,2.807,.069},wet,.021);
        for(double dx:{-.62,.62}){
            V a=foot+X*dx;
            m.plate(a+Z*7.62,{.114,1.1,15.287},verdigris);
            m.plate(a+Z*7.59,{.162,.881,15.113},tone(verdigris,.69));
            for(double dy:{-.507,.507}){
                m.plate(a+V{0,dy,7.638},{.221,.116,15.27},iron);
                if(m.detail>1)for(int j=0;j<26;++j)m.bolt(a+V{dx*.166,dy,.52+j*.56},X*(dx<0?-1.:1.),.042);
            }
        }
        for(int l=0;l<12;++l){
            V start=foot+V{-.637,-.491*k,.31+1.25*l};
            m.bar(start,start+V{1.274,0,1.25},.093,.128,verdigris);
            m.bar(start+X*1.274,start+Z*1.25,.093,.128,verdigris);
            m.plate(start+V{.637,.491*k,0},{1.444,1.185,.101},iron,.013);
        }
        for(int i=0;i<3;++i)m.plate(foot+Z*(15.41+.216*i),{1.672+.18*i,1.565+.185*i,.186},verdigris,.031);
        m.tube(foot+V{0,0,15.93},foot+V{0,0,16.5},.26,iron,10);
        m.egg(foot+Z*16.53,{.111,.108,.196},ember,9,7);
        m.plate(foot+Z*3.09-X*.713,{.076,.693,1.367},brass,.018);
        m.text("1886",foot-X*.764+Z*3.36,.145,dark,.71);
        for(int z=0;z<5;++z)m.plate(foot+V{-.769,0,3.093-.075*z},{.009,.415*noise(z+32),.022},bronze);
    }
    m.plate({0,0,14.57},{1.053,12.23,1.291},verdigris,.041);
    for(int x:{-1,1}){
        for(double z:{13.872,14.01,15.16,15.31})
            m.plate({.566*x,0,z},{.142,13.624,.103},brass,.017);
        for(int j=0;j<16;++j)m.plate({.569*x,-5.19+.692*j,14.565},{.116,.087,1.128},iron);
        for(double r:{5.43,5.681,5.925})m.ring({.407*x,0,7.436},X,r,.106,verdigris,42,0,pi);
        for(int j=-9;j<=9;++j){
            double y=.54*j,h=7.436+std::sqrt(5.92*5.92-y*y);
            m.tube({.39*x,y,h},{.39*x,y,13.91},.057,iron,6);
            if(j%2==0)m.orb({.61*x,y,h-.664},.069,warm,8);
        }
    }
    for(double k:{-1.,1.}){
        for(int i=0;i<14;++i){
            V foot{.846*k,0,1.19+i*.841};
            m.plate(foot+Y*6.131,{.096,.187,.117},warm);
            m.plate(foot-Y*6.131,{.096,.187,.117},warm);
        }
        m.plate({.86*k,0,13.773},{.17,10.91,.114},warm);
    }
    m.text("FREEDOM BRIDGE",{-.677,0,14.568},.67,white,.778);
}
void strand(Mill& m,V a,V b,double sag,int posts){
    auto at=[&](double u){return blend(a,b,u)-Z*(4.*sag*u*(1.-u));};
    for(int k:{-1,1}){
        std::vector<V> path;
        for(int i=0;i<=posts*3;++i)path.push_back(at(double(i)/posts/3.)+Y*(k*.08));
        m.line(path,.079,k<0?iron:verdigris,m.detail==2?9:5);
    }
    for(int i=1;i<posts;++i){
        V top=at(double(i)/posts);
        m.tube(top,top.flat()-Z*.496,.035,iron,6);
        m.plate(top,{.21,.381,.252},verdigris);
        m.tube(top,top+Z*.264,.029,dark,5);
        m.egg(top+Z*.27,{.137,.132,.158},warm,8,6);
        for(double k:{.25,.5,.75}){
            V p=at((i-k)/posts);
            m.plate(p+Z*.087,{.136,.148,.186},warm);
        }
        if(i%3==0)m.light(top-Z*.31,0xffbe68,91.,3.76);
    }
}
void gaslamp(Mill& m,V base){
    auto a=m.offset(base);
    a.lathe({},Z*3.93,{{0,0},{0,.192},{.056,.145},{.094,.091},{.101,.121},{.125,.074},
        {.796,.054},{.801,.109},{.826,.091},{.845,.041},{.903,.059},{.986,.038},{1,0}},verdigris,13);
    for(double z:{.161,.416,3.18,3.26,3.48})a.ring(Z*z,Z,.094,.014,brass,13);
    for(int x:{-1,1}){
        a.bend(Z*3.07,{.538*x,0,3.96},{.632*x,0,3.436},.048,iron,10);
        a.cone({.632*x,0,3.442},{.632*x,0,3.317},.064,.216,bronze);
        a.cone({.632*x,0,3.322},{.632*x,0,2.942},.165,.109,warm,9);
        a.tube({.632*x,0,2.912},{.632*x,0,2.972},.124,iron,9);
        for(int i=0;i<6;++i){
            V n=aim(2*pi*i/6.);
            a.tube(V{.632*x,0,3.32}+n*.171,V{.632*x,0,2.93}+n*.106,.013,iron,5);
        }
    }
    a.light({0,0,2.814},0xffb865,311.,6.1);
}
void road(Mill& m,double start,double finish,double w){
    if(finish<=start)return;
    double span=finish-start;
    V c{(start+finish)*.5,0,0};
    m.plate(c-Z*.298,{span,w,.596},wet,.016);
    if(w<5.)return;
    for(double k:{-1.,1.}){
        for(int i=0;i<2;++i)m.plate(c+V{0,k*(3.04+.112*i),.003},{span,.052,.004},peel);
        m.plate(c+V{0,k*4.71,-.013},{span,1.421,.038},curb);
        if(k>0&&start<22.4&&finish>26.34){
            for(auto range:{std::pair<double,double>{start,22.4},{26.34,finish}})
                m.plate({.5*(range.first+range.second),5.334,.083},{range.second-range.first,.41,.226},verdigris,.035);
        }else m.plate(c+V{0,k*5.334,.083},{span,.41,.226},verdigris,.035);
    }
    for(double x=start+.7;x<finish-.32;x+=2.1)m.plate({x,0,.005},{.612,.064,.005},peel);
    m.plate(c-Z*.617,{span,10.73,.114},iron);
}
void checkPoint(Mill& m,V at,double w){
    double length=w*.45;
    for(double k:{-1.,1.}){
        V foot=at+Y*(k*length);
        m.bar(foot-X*.36,foot+Z*1.264,.089,.104,oak);
        m.bar(foot+X*.36,foot+Z*1.264,.089,.104,oak);
        m.tube(foot+Z*1.174,foot+Z*1.336,.064,iron);
        m.orb(foot+Z*1.373,.077,warm,9);
    }
    for(double z:{.541,1.031}){
        m.plate(at+Z*z,{.13,w,.238},cream,.015);
        m.stripe(at+V{-.067,0,z},-Y,Z,w,.201,{0xe54733},.381);
    }
}
void van(Mill& m){
    m.plate(Z*1.05,{4.642,1.927,1.29},cream,.128);
    m.plate({.64,0,1.98},{3.384,1.939,1.116},cream,.104);
    m.plate({-1.42,0,1.465},{1.19,1.741,.94},dark,.097);
    m.plate({-1.67,0,.875},{1.408,1.961,.852},cream,.114);
    m.plate({-2.378,0,.721},{.122,1.962,.242},iron,.029);
    for(double y:{-1.,1.}){
        V front{-2.371,.689*y,.936};
        m.plate(front,{.061,.323,.207},warm,.029);
        m.light(front-X*.157,0xffdfa9,383.,7.2,{-1.,-.06*y,-.16},22.);
        for(double x:{-1.469,1.414}){
            V foot{x,y*.976,.423};
            m.tube(foot-Y*.141,foot+Y*.141,.423,black,16);
            m.tube(foot,foot+Y*.152*y,.294,steel,14);
            m.tube(foot,foot+Y*.181*y,.131,iron,10);
        }
        m.plate({.643,.974*y,1.86},{3.224,.053,.743},teal);
        m.type("CITY NEWS",{.542,1.011*y,1.854},X*-y,Z,.303,cream,.82);
        m.plate({-1.474,1.002*y,1.612},{.894,.042,.522},milky);
    }
    m.tube({1.553,0,2.482},{1.553,0,3.181},.071,iron);
    V ctr{1.553,0,3.253},dir=V{-.574,-.57,.81}.unit();
    m.lathe(ctr-dir*.103,ctr+dir*.22,{{0,.001},{.2,.25},{.57,.51},{1,.728},{1,.761},
            {.57,.55},{.2,.3},{0,.001}},zinc,22);
    for(int i=0;i<3;++i)m.tube(ctr+along(dir).turn(aim(i*2.*pi/3.))*.724+dir*.22,ctr+dir*.594,.021,iron,8);
    m.orb(ctr+dir*.594,.098,bronze);
    m.tube({-.614,.714,2.43},{-.56,.714,4.47},.019,iron,6);
    m.orb({-.56,.714,4.488},.054,ember,8);
}
}
void suspension(Mill& m,bool water){
    for(double x:{-15.,29.81,75.29}){
        auto ironwork=m.offset(X*x);
        suspensionTower(ironwork);
    }
    road(m,-28.61,5.04,11.23);
    road(m,7.2925,9.2875,3.5);road(m,12.31,97.81,11.23);
    for(double k:{-1.,1.}){
        V a{-15.,k*5.776,15.64},b{29.81,k*5.776,15.64},c{75.29,k*5.776,15.64};
        strand(m,a,b,9.681,26);strand(m,b,c,9.681,27);
        strand(m,{-28.61,k*5.776,1.23},a,1.48,9);
        strand(m,c,{97.81,k*5.776,1.23},1.48,14);
        for(double z:{-.81,-1.47,.541,1.136}){
            V at{0,k*5.39,z};
            bool gap=k>0;
            m.tube(at-X*28.62,at+X*(gap?22.56:97.74),z<0?.112:.043,verdigris,8);
            if(gap)m.tube(at+X*26.,at+X*97.76,.043,verdigris,8);
        }
        for(int j=-20;j<68;++j){
            V at{j*1.437,k*5.39,0};
            if(!(k>0&&at.x>22.55&&at.x<26.))m.tube(at-Z*.575,at+Z*1.173,.051,iron,6);
            if(!(k>0&&at.x>21.09&&at.x<26.))m.bar(at-Z*1.46,at+V{1.437,0,-.76},.122,.121,verdigris);
            if(j%6==0)gaslamp(m,at-Y*.33*k);
            if(!(k>0&&at.x>22.55&&at.x<26.)){
                m.plate(at+Z*1.19,{.114,.136,.138},warm);
                if(j%2==0)m.plate(at+V{0,.229*k,-.45},{1.361,.23,.158},warm);
            }
        }
        for(int j=0;j<3;++j){
            V foot{(j?33.9+13.*j:21.3),k*(j?4.21:5.09),0};
            if(!j&&k>0)continue;
            auto truck=m.offset(foot,spin(Z,.039*k));
            van(truck);
        }
        for(int i=0;i<3;++i){
            V at{11.98+.81*i,k*(4.866-.214*i),0};
            auto person=m.offset(at,spin(Z,k*.22));
            cast::ensemble(person,214+i,1,.127,true);
        }
        checkPoint(m,{13.45,k*3.794,0},2.603);
        m.plate({8.291,1.696*k,.081},{1.97,.083,.162},hazard);
    }
    for(int i=0;i<3;++i){
        double x=i==0?4.991:i==1?12.399:8.28;
        m.stripe({x,0,.011},Y,X,i==2?3.48:10.76,.078,hazard);
    }
    if(!water)return;
    auto river=m.newPart("Below the bridge",{},false);
    river.plate({31.74,0,cityMoor.z+keelWater-.165},{200.32,421.,.33},{0x224853,Finish::Water});
    for(int k=0;k<132;++k){
        V at{-16.+noise(k+371)*111.,(k%2?-1.:1.)*(5.52+34.*noise(k)),cityMoor.z+keelWater+.013};
        double w=.054+.176*noise(k+190);
        river.egg(at,{w*1.71,w,.014},tone(k%4?milky:warm,.63),6,4);
    }
}
void terminal(Mill& m){
    Pair posts=pairFor(Rig::Rail);
    for(V p:{posts.a,posts.b}){
        bollard(m,p,0);
        m.tube(p-Z*.58,p-Z*.102,.061,hazard,10);
        m.ring(p-Z*.133,Z,.071,.014,warm);
    }
    watchman(m,Camera::Tracker);
    m.tube({10.061,-4.2,-.794},{10.061,-4.2,3.871},.117,verdigris);
    auto blockade=m.newPart("Tracker barricade",[](const Cue& c){
        return Transform{Z*(-1.82*ease(c.play.down(Camera::Tracker)?
              1.-c.p().eyes[index(Camera::Tracker)].spin/1.55:0.))};
    });
    for(double k:{-1.,1.})checkPoint(blockade,{4.94,k*2.476,0},4.93);
    ballTray(m,Room::Bridge,supplyTable+Z*.728);
    m.text("SUPPLIES",supplyTable+V{.021,0,.41},.091,cream,.841);
    for(V hook:railGrab){
        for(int k:{-1,1}){
            V knot{hook.x,5.74*k,6.37};
            m.tube(knot,knot-Z*1.23,.061,iron,9);
            m.bend(knot,knot-Z*1.511,hook+Y*k*.41,.038,black,11);
            m.tube(hook+Y*k*.24,hook+Y*k*.455,.069,brass);
        }
        m.tube(hook-Y*.37,hook+Y*.37,.049,hazard,11);
        m.ring(hook+Y*.305,Y,.062,.017,mint);
        m.ring(hook-Y*.305,Y,.062,.017,mint);
        m.light(hook-Z*.19,0xffca7c,72.,2.45);
    }
    ladderQuay(m);
    boat(m,cityMoor,false);
}
void ladderQuay(Mill& m){
    for(double k:{-1.,1.}){
        V post{24.556+1.647*k,5.562,0};
        bollard(m,post+Z*1.32,0);
        m.tube(post+Z*1.31,post+Z*1.436,.033,iron);
        m.orb(post+Z*1.478,.077,warm,10);
        V bottom=post+V{0,2.346,-2.42};
        m.bar(post-Z*.145,bottom-Z*.145,.136,.224,iron);
        m.bar(post+Z*.937,bottom+Z*.937,.066,.057,brass);
        m.bar(bottom-Z*1.89,bottom+Z*.938,.144,.17,walnut,.023);
        for(int i=1;i<5;++i){
            V root=blend(post,bottom,i/5.);
            m.tube(root-Z*.27,root+Z*.949,.023,iron,8);
        }
        m.tube(bottom+Z*.922,bottom+Z*1.018,.096,bronze,10);
        m.orb(bottom+Z*1.11,.083,warm,12);
    }
    for(int i=0;i<11;++i){
        V foot{24.55,5.694+i*.212,-.054-.22*(i+1)};
        m.plate(foot,{3.197,.222,.108},walnut,.014);
        m.plate(foot+V{0,.076,.054},{3.112,.029,.011},hazard);
    }
    m.plate({24.55,8.177,-2.49},{3.37,.587,.14},oak,.011);
    m.plate({25.663,5.474,.941},{.952,.083,.357},petrol,.019);
    m.type("BOAT",{25.663,5.426,.941},X,Z,.177,cream,.91);
    m.tube({25.667,5.474,.01},{25.667,5.474,.924},.045,iron,9);
    // Ring the boarding bell from solid decking. Arthur moors below this landing.
    m.tube(jetty-Z*.47,jetty+Z*.37,.038,verdigris,9);
    m.tube(jetty+Z*.37,jetty+V{0,.316,.37},.032,bronze);
    m.lathe(jetty+V{0,.278,.095},jetty+V{0,.278,.363},{{0,.171},{.18,.13},{.69,.1},{.93,.071},{1,.024}},brass);
    m.orb(jetty+V{0,.261,.073},.045,dark);
    m.bend(jetty+V{0,.258,.086},jetty+V{0,.123,0},jetty,.013,cream);
    m.text("BOARD",jetty+V{-.044,.087,-.169},.063,hazard);

}
}
