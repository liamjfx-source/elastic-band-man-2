#include "BTEStage.h"
namespace bte::art {
void cable(Mill& m,V a,V b,double sag,Ink c,double r){m.bend(a,(a+b)*.5-Z*sag,b,r,c,m.detail?14:5);}
void spiral(Mill& m,V a,V b,double radius,double thickness,double turns,Ink ink){
    auto f=along(b-a);
    std::vector<V> path;int n=int(std::ceil(turns*(m.detail?12:6)));
    for(int i=0;i<=n;++i){
        double q=double(i)/n,t=q*2*pi*turns;
        path.push_back(blend(a,b,q)+(f.x*std::cos(t)+f.y*std::sin(t))*radius);
    }
    m.line(path,thickness,ink,5);
}
void gauge(Mill& m,V p,double r,double value){
    Mill d=m.offset(p,{},r);
    d.lathe(X*.17,-X*.07,{{0,0},{0,1.03},{.83,1.03},{1,.93},{1,0}},bronze,24);
    d.tube(-X*.061,-X*.08,.89,sheet,28);
    d.ring(-X*.08,X,.925,.046,brass,28);
    for(int k=0;k<=16;++k){
        double a=blend(-2.01,2.01,k/16.);
        V ray=Y*std::sin(a)+Z*std::cos(a);
        d.tube(ray*(k%4?.68:.56)-X*.088,ray*.777-X*.088,k%4?.011:.021,k<13?dark:red,4);
    }
    double a=blend(-2.01,2.01,value);
    V ray=Y*std::sin(a)+Z*std::cos(a);
    d.cone(-X*.114-ray*.19,ray*.75-X*.114,.053,.01,red,5);
    d.tube(-X*.09,-X*.158,.11,black,10);
    d.text("KG",{-0.09,0,-.41},.17,iron);
}
void tap(Mill& m,V p,double radius,Ink color){
    double r=radius;
    m.tube(p+X*(r*.18),p-X*(r*.12),r*1.28,bronze,20);
    m.tube(p-X*(r*.12),p-X*(r*.27),r*1.12,black,20);
    m.egg(p-X*(r*.25),{r*.4,r,r},color);
}
void wheel(Mill& m,V p,V n,double r,Ink color){
    auto f=along(n);
    m.ring(p,n,r,.086*r,color,26);
    m.tube(p-n*(r*.145),p+n*r*.145,.22*r,brass,10);
    m.bolt(p+n*r*.145,n,r*.087,dark);
    for(int i=0;i<5;++i){
        double a=2.*pi*i/5.;
        V v=(f.x*std::cos(a)+f.y*std::sin(a))*r;
        m.cone(p+v*.16,p+v,.092*r,.061*r,color,7);
    }
}
void label(Mill& m,V p,std::string_view name,double h,Ink color){
    double width=h*(name.size()*.88+1.);
    m.plate(p,{.018,width,1.69*h},brass,.006);
    m.plate(p-X*.009,{.005,width-.012,1.53*h},dark);
    m.text(name,p-X*.013,h,color,.88);
}
void brassFrame(Mill& m,V p,V d,Ink skin){
    m.plate(p,d,bronze,.014);
    V s=p-X*.009;
    m.plate(s,{d.x,d.y-.027,d.z-.027},skin,.008);
    for(int i:{-1,1})for(int k:{-1,1})m.bolt(s-X*d.x*.5+Y*i*(d.y*.5-.031)+Z*k*(d.z*.5-.031),-X,.009);
}
void bulletLamp(Mill& m,V p,Ink color){
    m.tube(p-Z*.16,p-Z*.099,.093,dark,12);
    m.egg(p,{.073,.073,.145},color);
    m.ring(p,Z,.086,.009,iron,13);
    for(int i=0;i<6;++i){
        V a=aim(i*pi/3.)*.084;
        m.bend(p+a-Z*.117,p+a*1.15+Z*.169,p+Z*.163,.0065,iron,7);
    }
    m.orb(p+Z*.16,.02,brass,8);
}
void keyLight(Mill& m,V p,double r,Ink color){
    m.lathe(p,p+Z*r,{{0,0},{0,r},{.12,r},{.18,.93*r},{.6,.55*r},{.65,.28*r},{1,.18*r},{1,0}},petrol,24);
    m.ring(p,Z,r,r*.039,copper,20);
    m.egg(p-Z*.02,{r*.88,r*.88,r*.15},color,18,7);
}
void articulated(Mill& m,V p,bool flip){
    int side=flip?1:-1;
    V mid=p+V{.19,.15*side,.36},chin=p+V{-.06,-.23*side,.61};
    m.lathe(p,p+Z*.11,{{0,0},{0,.119},{.23,.119},{.39,.083},{.58,.042},{1,.032},{1,0}},dark);
    for(double k:{-1.,1.}){
        V y=Y*.022*k;
        m.bar(p+Z*.081+y,mid+y,.018,.022,iron,.004);
        m.bar(mid+y,chin+y,.018,.022,iron,.004);
    }
    for(V a:{p+Z*.083,mid,chin}){
        m.tube(a-Y*.045,a+Y*.045,.033,bronze,14);
        m.bolt(a-Y*.045,-Y);m.bolt(a+Y*.045,Y);
    }
    spiral(m,mid-Y*.051,blend(mid,p,.5)-Y*.051,.013,.0028,9.,steel);
    m.bend(p+Z*.1,mid+Z*.3,chin,.006,black);
    V head=chin+V{-.088,-side*.056,-.12};
    m.tube(chin,head,.032,brass);
    auto cap=m.offset(head,spin(Y,.27));
    cap.lathe({},Z*.128,{{0,.135},{.08,.135},{.18,.122},{.69,.086},{.81,.051},{1,.041},{1,0}},petrol,26);
    cap.ring({},Z,.13,.006,brass,28);
    auto pool=m.newPart("Workbench lamp",[](const Cue& c){return hide(!c.p().lamp);},false);
    pool.egg(head-Z*.014,{.091,.09,.034},flip?cold:warm);
    pool.light(head-Z*.053,flip?0xb5eaff:0xffce8b,76.,1.95,{-.18,0,-1.},47.);
}
void loopSpool(Mill& m,V p,double r,double height,Ink rubberColor){
    m.lathe(p,p+Z*height,{{0,0},{0,r},{.09,r},{.1,r*.37},{.9,r*.37},{.91,r},{1,r},{1,0}},oak);
    m.tube(p+Z*height,p+Z*(height+.003),r*.17,black,10);
    m.tube(p+Z*height*.095,p+Z*height*.91,r*.75,rubberColor,16);
    if(m.detail){
        spiral(m,p+Z*height*.11,p+Z*height*.87,r*.75,height*.035,12.,rubberColor);
        auto o=m.offset(p+Z*height*.51,spin(X,.26));
        o.ring({},Z,r*.79,height*.029,rubberColor,16);
    }
}
void supply(Mill& m,V p){
    m.tube(p,p+Z*.035,.157,dark,14);
    loopSpool(m,p+Z*.035,.118,.211,lemon);
    m.ring(p+Z*.136,Z,.135,.008,cream,20);
    m.ring(p+Z*.105,Z,.135,.008,black,20);
    m.tube(p+Z*.24,p+Z*.31,.022,brass,10);
}
void teacup(Mill& m,V p){
    m.lathe(p,p+Z*.131,{{0,0},{0,.042},{.04,.055},{.91,.06},{1,.06},{1,.054},{.93,.054},{.74,.049},{.74,0}},cream,19);
    m.tube(p+Z*.099,p+Z*.101,.052,{0x422314,Finish::Lacquer},20);
    for(double z:{.032,.066})m.tube(p+Z*z,p+Z*(z+.011),.0598,teal,18);
    m.ring(p+Z*.13,Z,.058,.0032,teal,18);
    m.ring(p+V{0,.059,.074},X,.041,.0078,cream,18,-pi*.58,pi*.56);
    m.ring(p-Z*.001,Z,.067,.002,{0x5a3823,Finish::Lacquer},21,.25,5.88);
}
void vise(Mill& m,V p){
    m.lathe(p,p+Z*.084,{{0,0},{0,.142},{.31,.142},{.44,.128},{.81,.116},{1,.135},{1,0}},red);
    m.plate(p+Z*.13,{.336,.187,.112},red,.019);
    m.plate(p+Z*.19,{.4,.109,.083},iron,.012);
    for(double side:{-1.,1.}){
        V jaw=p+V{.105*side,0,.252};
        m.plate(jaw,{.105,.205,.133},red,.023);
        m.plate(jaw-X*.039*side+Z*.061,{.047,.212,.057},steel,.006);
        m.plate(jaw-X*.061*side+Z*.062,{.011,.2,.054},iron);
        for(int i=0;i<11;++i)m.tube(jaw+V{-.068*side,.017*i-.091,.041},jaw+V{-.068*side,.017*i-.078,.08},.002,steel,4);
    }
    // The leading screw side has lost the paint around the jaws and housing.
    if(m.detail>1)for(int j=0;j<21;++j){
        V at=p+V{-.1683,-.072+noise(96+j)*.144,.106+noise(821+j)*.046};
        m.tri(at,at+Y*(.004+noise(j+5)*.011),at+Z*(.002+noise(j+1)*.004),j%3?zinc:dark);
    }
    V grip=p-X*.243+Z*.144;
    m.tube(grip,p+Z*.144,.034,steel);
    m.tube(grip-X*.027,grip+X*.028,.043,bronze);
    m.tube(grip-Z*.124,grip+Z*.151,.012,steel,10);
    for(double z:{-.124,.151})m.orb(grip+Z*z,.021,steel,8);
}
void hammer(Mill& m,V p){
    m.cone(p,p+X*.315,.024,.018,oak,9);
    m.plate(p+X*.309,{.056,.146,.053},iron,.009);
    m.tube(p+X*.31+Y*.058,p+X*.31+Y*.105,.028,zinc,12);
}
void pliers(Mill& m,V p){
    for(double k:{-1.,1.}){
        m.bend(p+Y*.051*k-Z*.15,p+Y*.05*k-Z*.035,p-Y*.015*k,.013,red);
        m.bend(p-Y*.016*k,p+Z*.043-Y*.023*k,p+Z*.082-Y*.005*k,.01,steel);
    }
    m.tube(p-X*.02,p+X*.02,.025,iron,12);m.bolt(p-X*.021,-X,.01);
}
void wrenches(Mill& m,V p,double w){
    m.plate(p,{.066,w,.87},walnut,.018);
    V originPt=p-X*.04;
    if(m.detail)for(double y=-w*.45;y<w*.45;y+=.069)for(int j=-5;j<=5;++j){
        V a=originPt+Y*y+Z*.065*j;m.tube(a+X*.006,a+X*.003,.006,dark,5);
    }
    for(int j=0;j<10;++j){
        V a=originPt+Y*(w*(.22-.066*j))+Z*.26-X*.03;double k=1.28-.066*j;
        V b=a-Z*.351*k;
        V shadow=X*.026+Y*.009-Z*.006;
        m.tube(a+shadow,b+shadow,.026*k,dark,7);
        m.tube(a+shadow+X*.003,a+shadow-X*.003,.044*k,dark,10);
        m.ring(b+shadow,-X,.034*k,.014*k,dark,12,-.69,pi+.69);
        m.tube(a+X*.04,a-X*.033,.011,bronze,8);
        m.ring(a,X,.026*k,.009*k,zinc,12);
        m.bar(a-Z*.026*k,b+Z*.031*k,.035*k,.012,steel,.003);
        m.ring(b,-X,.035*k,.011*k,steel,13,-.69,pi+.69);
    }
    pliers(m,originPt-X*.04+Y*.37*w+Z*.153);
    for(int j=0;j<4;++j){
        V a=originPt-X*.045+Y*(w*.17+.058*j)-Z*.225;
        m.tube(a,a+Z*.135,.006,zinc,7);m.cone(a-Z*.11,a,.022,.015,j%2?red:hazard);
        m.tube(a-Z*.007,a+Z*.011,.021,black,9);
    }
}
void toolbox(Mill& m,V p,Ink paint){
    m.plate(p+Z*.102,{.27,.495,.195},paint,.016);
    m.plate(p+Z*.178,{.275,.499,.012},iron);
    m.plate(p+Z*.217,{.255,.475,.056},paint,.024);
    for(double s:{-.14,.14})m.plate(p+V{-.139,s,.171},{.019,.042,.059},brass,.007);
    m.line({p+V{0,-.086,.24},p+V{0,-.086,.286},p+V{0,.086,.286},p+V{0,.086,.24}},.012,black,9);
}
void notepad(Mill& m,V p){
    m.plate(p+Z*.009,{.303,.229,.018},walnut,.004);
    m.plate(p+Z*.021,{.288,.206,.006},sheet);
    m.plate(p+V{.125,0,.027},{.034,.124,.006},bronze);
    m.type("VOSS / 001",p+V{.086,0,.025},Y,X,.015,dark);
    for(int j=0;j<9;++j){
        double w=.105+noise(j+17)*.067;
        m.plate(p+V{.055-.017*j,.083-w*.5,.025},{.0017,w,.001},iron);
    }
    m.tube(p+V{-.11,-.126,.005},p+V{.064,-.119,.005},.006,teal,8);
}
}
