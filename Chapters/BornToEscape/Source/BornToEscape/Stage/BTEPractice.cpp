#include "BTEStage.h"
namespace bte::art {
namespace {
constexpr Ink pad{0x327a7e,Finish::Rubber},leather{0x945334,Finish::Rubber};
void cushion(Mill& m,V p,V d,Ink colour){
    m.plate(p,d,colour,.067);
    for(double k:{-.44,.44}){
        double z=d.z*k;
        m.plate(p+V{0,0,z},{d.x+.004,d.y+.004,.014},cream,.006);
    }
}
void mark(Mill& m,V p,std::string_view title,int station){
    m.plate(p+Z*.009,{.637,2.205,.015},petrol,.006);
    m.type(title,p+Z*.019,Y,X,.172,white,.87);
    m.type(std::to_string(station),p+V{0,-1.42,.014},Y,X,.32,hazard);
}
void safety(Mill& m,V p,double distanceY){
    m.tube(p,p+Y*distanceY,.052,iron);
    for(double sign:{-1.,1.}){
        V a=p+Y*(sign<0.?0.:distanceY);
        m.tube(a-Z*a.z,a,.059,iron);
        m.tube(a-Z*a.z,a-Z*(a.z-.77),.109,pad,12);
        m.ring(a-Z*(a.z-.77),Z,.108,.018,hazard);
    }
}
void lift(Mill& m,V p,bool upper){
    auto car=m.newPart("Lift and controls",[upper,p](const Cue& q){
        return Transform{p+(upper?V{}:Z*(ease(q.play.lesson.lift)*9.4))};
    });
    car.plate({0,0,-.028},{2.3,2.41,.077},iron,.014);
    car.ring({0,0,.022},Z,.895,.015,hazard,30);
    for(int i:{-1,1}){
        car.tube({i*1.067,-1.111,0},{i*1.067,-1.111,1.22},.044,brass);
        car.tube({i*1.067,-1.111,1.22},{i*1.067,-.034,1.22},.035,iron);
        car.tube({i*1.067,-.034,.0},{i*1.067,-.034,1.22},.042,iron);
    }
    car.tube({-1.067,-1.111,1.213},{1.067,-1.111,1.213},.031,bronze);
    car.plate({0,-1.036,.867},{.369,.128,.651},jade,.021);
    car.tube({0,-.961,1.027},{0,-.921,1.027},.087,mint);
    car.type(upper?"DOWN":"UP",{0,-.966,.794},X,Z,.067,white);
    car.type(upper?"TRAINING":"BACK TO LAB",{0,0,.032},Y,X,.152,cream,.88);
    for(double k:{-1.,1.}){
        V post=p+V{1.15*k,-1.29,0};
        m.tube(post,post+Z*(upper?2.94:9.4),.075,dark);
        pipeRack(m,post-Y*.134,post-Y*.134+Z*(upper?2.91:9.4),.046,bronze,upper?3:8);
    }
    V header=p+V{0,-1.29,2.62};
    m.plate(header,{2.46,.213,.561},petrol,.025);
    m.type(upper?"PRACTICE":"LIFT TO LAB",header+Y*.115,X,Z,.193,warm,.92);
    m.light(header+V{0,.44,-.31},0xffc479,154.,3.55,{0.,.2,-1.},52.);
    if(!upper){
        for(double k:{-1.,1.})m.plate({1.26*k,0,7.1},{.16,2.591,4.64},dark);
        m.plate({0,-1.49,7.1},{2.65,.12,4.64},iron);
        m.plate({0,1.34,7.1},{2.65,.12,4.64},iron);
        for(int i=0;i<4;++i)m.plate({0,1.264,5.37+1.08*i},{1.64,.027,.081},warm);
    }
}
}
void liftEntrance(Mill& m){lift(m,practiceLift,true);}
void gym(Mill& m){
    for(int a=0;a<15;++a)for(int b=-6;b<6;++b){
        V p{-1.+1.8*a,(b+.5)*1.8,-.047};
        m.plate(p,{1.791,1.79,.094},tone(pad,.68+.154*noise(37*a+b+7)),.011);
    }
    for(int k:{-1,1}){
        m.plate({11.6,10.96*k,2.58},{28.,.32,5.2},{0xad7d56,Finish::Brick});
        for(double z:{.292,1.07,4.12})m.plate({11.6,10.76*k,z},{28.,.12,.09},copper);
        pipeRack(m,{-1.85,10.44*k,4.626},{25.,10.44*k,4.626},.108,iron,8);
        for(int i=0;i<6;++i){
            V a{.64+4.54*i,10.33*k,0};
            m.tube(a,a+Z*5.1,.178,petrol,12);m.tube(a,a+Z*1.37,.228,leather);
            bulletLamp(m,a+V{0,-k*.23,2.532},warm);
        }
    }
    for(double x:{-2.043,25.24})m.plate({x,0,2.576},{.27,22.,5.21},{0x718577,Finish::Tile});
    m.plate({13.61,0,5.19},{24.5,22.,.168},dark);
    for(double x:{3.,9.,15.,21.}){
        m.plate({x,0,4.963},{.18,21.6,.189},iron);
        for(double y:{-6.,0.,6.}){
            m.plate({x,y,4.818},{.38,2.4,.164},bronze,.04);
            m.plate({x,y,4.721},{.31,2.26,.029},warm);
            m.light({x,y,4.6},0xffe1b8,694.,8.3,{0,0,-1},63.);
        }
    }
    lift(m,{},false);
    for(int i=0;i<13;++i)for(double k:{-1.,1.})
        m.plate({1.41+i*1.68,2.34*k,.005},{1.227,.069,.009},cream);
    // Equipment lockers, demonstration bands and the cushioned test floor.
    auto lockers=m.offset({8.24,-10.13,0},spin(Z,-pi*.5));
    for(int i=0;i<3;i++)locker(lockers,{0,i*2.2-2.2,0},7,4,i==1?teal:petrol);
    auto kit=m.offset({14.37,-10.13,0},spin(Z,-pi*.5));
    wrenches(kit,{0,0,1.746},3.28);
    station(kit,{-.02,0,0},3.71,1.,petrol);toolbox(kit,{0,.726,.96},red);
    gripArm(kit,{-.21,-.64,.96},{-.19,-.42,1.221},.044,lemon);
    for(int i=0;i<5;++i)loopSpool(kit,{-.17,-1.54+i*.195,.96},.084,.173,loops[i%3]);
    for(int i=0;i<8;++i){
        V at{4.24+i*2.52,10.49,2.182};
        m.tube(at,at-Y*.47,.035,bronze);
        for(int j=0;j<3;++j)m.ring(at-Y*(.11+j*.083)-Z*.506,Y,.493,.032,loops[(i+j)%3],26);
    }
    m.type("TRY ANY STATION",{13.,-10.759,3.53},X,Z,.391,warm);
    m.type("CATCH / SWING / LAND",{12.54,10.769,3.52},-X,Z,.398,cream);
    V board{1.92,-2.035,1.31};
    m.plate(board,{.134,1.28,1.68},petrol,.043);
    for(int j=0;j<14;++j){
        V p=board+V{-.077,.41,.599-j*.092};
        m.tube(p,p-X*.025,.029,black,9);
        auto stamps=m.newPart("Station mark",[j](const Cue& c){return hide(!(c.p().lessons&(1u<<j)));},false);
        stamps.orb(p-X*.039,.028,mint,8);
        std::string title=drillNames[j];for(auto& ch:title)if(ch>='a'&&ch<='z')ch-=32;
        m.text(title,p-Y*.522,.065,cream,.76);
    }
    label(m,board+V{-.087,0,.732},"TRIED IT",.083,warm);
    for(int k:{-1,1})m.tube({1.92,-2.038+k*.491,0},{1.92,-2.038+k*.491,.624},.045,iron);
    tap(m,{1.814,-2.035,.558},.049,lemon);
    m.plate({3.554,1.85,1.02},{.426,.424,2.04},petrol,.035);
    tap(m,{3.302,1.85,2.04},.137,lemon);
    auto on=m.newPart("Reach acknowledged",[](const Cue& c){return hide((c.play.lesson.rack&1u)==0);});
    on.ring({3.264,1.85,2.04},X,.177,.014,mint);
    label(m,{3.321,1.85,1.481},"REACH",.053,cream);
    mark(m,{2.68,0,0},"JUMP",2);
    cushion(m,{4.885,0,.205},{1.87,2.84,.41},leather);
    m.type("LAND",{4.85,0,.417},Y,X,.36,cream);
    mark(m,{7.008,0,0},"STRETCH",3);
    m.tube({10.52,0,0},practicePad,1.26,pad,36);
    m.ring(practicePad,Z,1.218,.024,lemon,40);
    m.ring(practicePad,Z,.69,.019,white,32);
    m.type("HERE",practicePad+Z*.011,Y,X,.244,cream);
    safety(m,{13.81,-1.96,4.45},3.92);
    m.tube({13.81,-.65,4.45},{13.81,.65,4.45},.071,hazard,12);
    mark(m,{12.83,0,0},"SWING",4);
    cushion(m,{20.85,.25,1.61},{.37,3.,3.22},leather);
    m.ring({20.653,.25,1.23},X,.85,.058,lemon,25);
    m.text("SPRING",{20.642,.25,1.23},.237,cream,.89);
    for(int k:{-1,1}){
        cushion(m,{15.4,4.36+k*.72,.84},{.43,.18,1.68},pad);
        cushion(m,{21.62,4.35+k*.73,.95},{.626,.97,1.9},pad);
    }
    cushion(m,{15.4,4.36,1.179},{.43,1.39,.975},leather);
    m.type("ROLL",{15.634,4.36,1.221},-Y,Z,.2,cream,.87);
    mark(m,{20.1,4.35,0},"SQUEEZE",7);
    station(m,{4.13,6.42,0},3.43,1.25,petrol);
    ballTray(m,Room::Workshop,{3.38,5.98,.728});
    auto posts=pairFor(Rig::Practice);
    bollard(m,posts.a,.96);bollard(m,posts.b,.96);
    supply(m,{3.821,5.09,.96});tap(m,{3.45,7.6,1.076},.068,jade);
    watchman(m,Camera::Target);
    m.tube({12.83,6.45,0},{12.83,6.45,3.644},.071,dark);
    for(int j=0;j<3;++j)m.ring({12.73,6.45,3.14},X,.641+j*.265,.053,j%2?red:cream,26);
    mechanism(m,Rig::Cushion);
    m.tube({3.55,-3.31,0},{3.55,-3.31,1.12},.089,bronze);
    tap(m,{3.493,-3.31,1.09},.073,mint);
    auto bumper=m.newPart("Soft punch",[](const Cue& c){
        return Transform{-X*(.86*peak(c.play.lesson.soft,.71)+.123*c.play.mech(Rig::Cushion).travel)};
    });
    cushion(bumper,{4.438,-3.763,.803},{.567,1.36,1.27},leather);
    m.tube({4.27,-4.381,0},{4.27,-4.381,1.881},.032,iron);
    label(m,{4.23,-4.381,1.84},"FOAM",.152,warm);
    for(int j=0;j<5;++j){
        V pos{5.63+j*2.525,-7.25,0};
        m.plate(pos+V{.26,0,.376},{.36,.9,.748},jade,.028);
        m.plate(pos+Z*.765,{.964,1.188,.063},oak,.021);
        std::string name=drillNames[9+j];for(char& ch:name)if(ch>='a'&&ch<='z')ch-=32;
        m.plate(pos+V{0,.581,.525},{.91,.031,.307},petrol,.012);
        m.type(name,pos+V{0,.601,.525},X,Z,.065,cream,.85);
        m.light(pos+V{-.19,0,2.35},0xffdfae,64.,2.36,{.24,0,-1},43.);
    }
    auto band=m.newPart("Loose practice band",[](const Cue& q){return hide(q.play.lesson.absorb);});
    band.ring({5.63,-7.25,1.15},X,.27,.035,lemon);
    auto wood=m.newPart("Wood stock",[](const Cue& c){return hide(c.play.lesson.wood>0);});
    for(double k:{-1.,1.})wood.tube({8.14+k*.092,-7.57,.902},{8.14+k*.092,-6.98,.902},.091,walnut);
    toolbox(m,{10.66,-7.25,.798},iron);
    auto hinge=m.newPart("Hinge",[](const Cue& c){return hide(c.play.lesson.part>0);});
    hinge.tube({10.603,-7.33,1.049},{10.603,-7.17,1.049},.033,brass);
    hammer(m,{12.98,-7.413,.824});notepad(m,{13.17,-7.05,.81});
    auto stool=m.newPart("Practice stool",[](const Cue& c){
        if(c.play.lesson.fitted)return Transform{};
        if(c.play.lesson.kit)return Transform{{-2.5,0,.1}};
        return hide(true);
    });
    stool.tube({15.72,-7.25,1.17},{15.72,-7.25,1.23},.268,pine,19);
    for(int j=0;j<3;++j){
        V dir=aim(j*2*pi/3.);
        stool.tube(V{15.72,-7.25,.79}+dir*.228,V{15.72,-7.25,1.186}+dir*.137,.027,oak,9);
    }
}
}
