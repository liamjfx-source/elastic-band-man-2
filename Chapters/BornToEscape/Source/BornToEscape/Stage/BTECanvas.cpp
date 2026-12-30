#include "BTECove.h"
namespace bte::art::cove {
namespace {
void blankets(Mill& m,V p,Ink colour,bool slumber){
    auto a=m.offset(p);
    a.plate({0,0,.067},{2.17,.821,.122},linen,.051);
    a.plate({0,0,.142},{2.123,.838,.039},twine,.012);
    a.egg({.783,.014,.197},{.297,.371,.11},linen,17,7);
    for(int k=0;k<13;++k){
        double x=-.974+.127*k;
        a.egg({x,0,.184},{.124,.401,.081+.017*noise(761+k)},tone(k%4==0?linen:colour,.92+.085*noise(k*11)),13,7);
    }
    a.line({{-1.054,.258,.184},{-1.04,.419,.19},{.36,.421,.187},{.483,.292,.228}},.013,rope);
    if(slumber)a.type("SLEEP",{.141,0,.29},Y,X,.072,linen);
}
void canvas(Mill& m,double k){
    auto roof=[k](double u,double v){
        double x=blend(-2.461,2.461,k<0?1-u:u);
        double y=blend(.007,2.071,v)*k;
        double z=3.31-1.429*v-.13*std::sin(pi*v)-.091*std::sin(pi*u)
            +.018*std::sin(pi*(u*22+v*.52))*(.3+.7*v);
        return V{x,y,z};
    };
    m.cloth(59,16,4.94,2.77,cloth,roof);
    auto side=[k](double u,double v){
        double x=blend(-2.268,2.268,k>0?1-u:u);
        double y=k*(1.637+.032*std::sin(17*u*pi+v)+.036*std::cos(v*2.7*pi));
        return V{x,y,.069+v*2.131};
    };
    m.cloth(53,15,4.574,2.257,tone(cloth,.853),side);
    for(double t:{.011,.239,.5,.755,.99}){
        std::vector<V> seam;
        for(int j=0;j<13;++j)seam.push_back(roof(t,j/12.)+Z*.011);
        m.line(seam,.012,twine,6);
        V eyelet=seam.back();
        m.ring(eyelet,Z,.043,.009,brass,11);
        if(t!=.239&&t!=.755){
            V peg=eyelet+V{-.336*std::cos(t*pi),.343*k,.061-eyelet.z};
            m.tube(eyelet,peg,.013,rope,7);m.tube(peg-Z*.072,peg+Z*.118,.019,iron,6);
        }
    }
    for(int j=-4;j<=4;++j){
        V buckle{j*.514,1.681*k,.17};
        m.plate(buckle,{.088,.024,.174},walnut,.009);
        m.bolt(buckle+Y*k*.017,Y*k,.018,brass);
    }
    for(double x:{-2.256,2.26}){
        V pole{x,1.577*k,.022};
        m.tube(pole,pole+Z*2.176,.054,walnut,11);
        m.tube(pole+Z*2.025,{x,0,3.238},.043,walnut,11);
    }
    // Roll the doors back to the posts. Clear capsule and chase camera can see the bed.
    auto flap=[k](double u,double v){
        V outer{-2.261,1.618*k,.043+v*2.079};
        V inner{-2.339,k*(.467+.863*std::sin(pi*(.711*v+.18))),.018+2.086*v};
        return blend(outer,inner,u)-X*(.057*std::sin(2.*pi*u)+.047*v);
    };
    m.cloth(18,23,.81,2.119,linen,flap);
    m.tube({-2.381,1.292*k,1.06},{-2.381,1.69*k,1.093},.043,rope);
    m.plate({-2.387,1.419*k,1.068},{.081,.082,.088},bronze,.012);
}
void campChair(Mill& m,V p){
    auto seat=m.offset(p,spin(Z,-.39));
    for(double k:{-1.,1.}){
        seat.bar({-.32,k*.24,0},{.25,k*.24,.83},.047,.053,oak,.01);
        seat.bar({.32,k*.24,0},{-.31,k*.24,.468},.047,.052,walnut,.01);
        seat.bolt({-.083,k*.267,.317},Y*k,.024,brass);
    }
    seat.cloth(7,8,.453,.526,{0x83734e,Finish::Cloth},[](double u,double v){
        return V{.43*(u-.5),.51*(v-.5),.433-.074*std::sin(u*pi)*std::sin(v*pi)};
    });
    seat.plate({.173,0,.706},{.041,.537,.19},cloth,.019);
}
}
void shack(Mill& m){
    V ctr{17.615,-2.63,0};
    auto tent=m.offset(ctr);
    tent.plate({0,0,.022},{4.711,3.281,.044},{0x827746,Finish::Cloth},.016);
    tent.plate({2.268,0,1.118},{.077,3.265,2.207},cloth);
    for(double x:{-2.276,2.271}){
        tent.tri({x,-1.656,2.061},{x,0,3.31},{x,1.656,2.061},tone(cloth,.93));
        tent.tube({x,-1.64,2.081},{x,1.643,2.081},.042,pine);
    }
    tent.tube({-2.482,0,3.223},{2.481,0,3.223},.049,walnut);
    for(double k:{-1.,1.})canvas(tent,k);
    blankets(m,sleepHere,{0xb94132,Finish::Cloth},true);
    V side{18.96,-3.426,.056};
    m.plate(side+Z*.214,{.768,.57,.429},walnut,.026);
    for(double k:{-.256,.266})m.plate(side+V{k,0,.435},{.086,.573,.027},oak);
    lantern(m,side+Z*.436,.857,true);teacup(m,side+V{-.249,.167,.454});
    m.plate({18.162,-3.259,.079},{.611,.413,.07},linen,.017);
    m.plate({18.118,-3.311,.12},{.554,.375,.066},teal,.023);
    for(double k:{-1.,1.}){
        V roll{16.113,-3.594+.216*k,.223};
        m.tube(roll-X*.396,roll+X*.396,.174,{0x7c955e,Finish::Cloth},19);
        for(double x:{-.25,.25})m.ring(roll+X*x,X,.171,.016,rope,15);
    }
    for(int i=0;i<8;++i){
        V peg{16.061+.416*i,-4.136,1.498+.143*std::cos(i*.78)};
        if(i<7)m.tube(peg,peg+V{.416,0,.143*(std::cos((i+1)*.78)-std::cos(i*.78))},.008,twine);
        m.plate(peg+V{0,.016,-.097},{.153,.019,.184},sheet);
        m.plate(peg+V{0,.029,-.113},{.121,.006,.102},i%2?teal:walnut);
        m.plate(peg+V{0,.036,.002},{.017,.019,.051},oak);
    }
    m.light(ctr+Z*2.079,0xffbc61,165.,4.52,{.411,0,-1},56.);
    m.light(sleepHere-X*.162+Z*.884,0xffefce,43.,2.521);
}
void newTitle(Mill& m){
    V at=deed;
    m.plate({at.x+.071,at.y,.741},{.111,.116,1.482},walnut,.011);
    m.plate(at,{.087,1.011,.462},oak,.029);
    m.plate(at-X*.045,{.027,.914,.377},petrol,.012);
    for(double k:{-1.,1.})for(double s:{-1.,1.})m.bolt(at+V{-.062,k*.412,.141*s},-X,.011,brass);
    auto mark=m.newPart("Offer on the gate",[](const Cue& c){return hide(c.p().home.owned);});
    mark.text("YOURS?",at-X*.063,.116,cream);
    auto title=m.newPart("The first plot",[](const Cue& c){return hide(!c.p().home.owned);});
    title.text("HOME",at+V{-.066,0,.056},.118,cream);
    title.text("ISLAND / 01",at+V{-.066,0,-.092},.049,hazard);
    for(int i=0;i<8;++i){
        auto pile=m.newPart("Gatherable logs",[i](const Cue& c){return hide(c.p().home.harvest&(1<<i));});
        V base=woodPile[i];
        auto a=pile.offset(base,spin(Z,.629*i));
        for(int j=0;j<5;++j){
            V centre{0,.136*((j%3)-(j<3?1.:.5)),j<3?.082:.201};
            V off={.339+.116*noise(i+j),.034*(j%2),.007};
            a.tube(centre-off,centre+off,.069,bark,11);
            for(double k:{-1.,1.}){
                V end=centre+off*k;
                a.tube(end,end+X*.005*k,.062,pine,12);
                a.ring(end+X*.006*k,X,.039,.003,walnut,12);
            }
            if(j%2)a.tube(centre+X*.248,centre+V{.314,-.046,.077},.018,bark);
        }
        for(double k:{-1.,1.})a.ring({.217*k,0,.112},X,.196,.014,rope,17);
        a.plate({0,0,.276},{.206,.112,.012},sheet);
        a.type("2",{0,0,.284},X,Y,.078,bronze);
    }
}
void plots(Mill& m){
    for(bool expanded:{false,true}){
        auto corners=m.newPart("Survey stakes",[expanded](const Cue& c){
            return hide(!c.p().home.owned||c.p().home.expanded!=expanded);
        });
        double east=expanded?30.66:23.1;
        for(double x:{12.02,east})for(double y:{expanded?-7.14:-5.12,expanded?9.:5.71}){
            V base{x,y,0};
            corners.tube(base,base+Z*.549,.036,walnut,8);
            corners.tube(base+Z*.438,base+Z*.586,.038,peel,8);
            corners.tri(base+Z*.573,base+Z*.473,base+V{0,.164,.536},berry);
        }
    }
}
void firepit(Mill& m){
    V p{19.18,2.98,0};
    for(int j=0;j<13;++j){
        V offset=aim(j*2.*pi/13.);
        m.egg(p+offset*.586+Z*.122,{.189,.184,.141+noise(78+j)*.054},tone(gneiss,.74+.471*noise(j)),8,5);
    }
    m.tube(p,p+Z*.052,.437,tone(gneiss,.48),19);
    for(int j=0;j<7;++j){
        V v=aim(j*2.*pi/7.);
        m.tube(p+v*.384+Z*.118,p-v*.028+Z*.419,.071,bark,9);
    }
    auto flame=m.newPart("Campfire",[](const Cue& c){return hide(!c.p().home.fire);},false);
    flame.light(p+Z*.632,0xff8a23,227.,3.322);
    for(int j=0;j<8;++j)flame.orb(p+aim(.787*j)*.227+Z*.116,.057,ember,7);
    campChair(m,{20.382,2.844,.018});
    lantern(m,{19.457,3.863,.019},.76,true);
}
}
