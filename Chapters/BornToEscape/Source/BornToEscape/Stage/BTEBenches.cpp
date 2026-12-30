#include "BTEStage.h"
namespace bte::art {
void station(Mill& m,V p,double width,double depth,Ink skin){
    V f=p-X*depth*.5;
    for(double i:{-.5,.5})for(double j:{-.5,.5}){
        V foot=p+V{i*(depth-.17),j*(width-.15),0};
        m.plate(foot+Z*.45,{.102,.095,.87},iron,.009);
        m.plate(foot+Z*.043,{.139,.134,.086},dark,.012);
        m.bolt(foot-X*.052+Z*.22,-X,.015,zinc);
    }
    m.plate(p+Z*.144,{depth-.12,width-.12,.054},skin,.018);
    m.plate(p+Z*.53,{depth-.113,width-.103,.648},skin,.012);
    m.plate(p+Z*.841,{depth-.06,width-.03,.069},iron,.011);
    for(int i=0;i<6;++i)m.plate(p+V{depth*((i+.5)/6.-.5),0.,.9175},
            {depth/6.-.0015,width,.085},tone(walnut,.92+noise(7+i)*.25),.004);
    m.plate(f+Z*.899,{.029,width+.012,.085},bronze,.01);
    for(double j:{-.5,.5}){
        V cap=p+Z*.915+Y*j*(width-.005);
        m.plate(cap,{depth+.032,.022,.09},bronze,.006);
        for(int i:{-1,1})m.bolt(cap+X*i*(depth*.5-.034)+Z*.043,Z,.009,zinc);
    }
    for(int j=1;j<width/.15;++j)m.bolt(f-X*.015+Z*.907+Y*(width*.5-j*.15),-X,.0075,zinc);
    for(int j=0;j<4;++j){
        double w=(width-.19)/4;V q=f+Y*((j-1.5)*w);
        brassFrame(m,q+Z*.386,{.056,w-.02,.319},tone(skin,1.12));
        m.bar(q+V{-.047,-.072,.46},q+V{-.047,.072,.46},.031,.025,brass,.005);
        for(int k=0;k<4;++k)m.plate(q+V{-.039,0,.311+k*.021},{.007,.19,.0095},dark);
    }
    if(m.detail)for(int i=1;i<58;++i){
        V q=p+V{(noise(i*37)-.5)*depth*.93,(noise(i*74)-.5)*width*.97,.9606};
        m.bar(q,q+V{.012*noise(8*i),.055*noise(7*i)-.03,0},.0015,.0005,i%3?bronze:pine);
    }
}
void drawer(Mill& m,V p,double w,double d,Ink finish,bool live){
    auto leaf=live?m.newPart("Drawer on twin runners",[](const Cue& c){return Transform{-X*(.45*ease(c.play.clock.drawer))};}):m;
    if(live){
        leaf.plate(p+V{d*.5,0,-.062},{d,w-.025,.035},walnut);
        leaf.plate(p+V{d,0,.02},{.023,w-.021,.185},oak);
        for(int k:{-1,1}){
            V a=p+Y*k*.5*(w-.048);
            leaf.plate(a+X*d*.5+Z*.012,{d,.023,.195},oak);
            leaf.tube(a+Z*.018,a+Z*.018+X*(d-.07),.014,steel,8);
        }
    }
    brassFrame(leaf,p,{.066,w,.216},finish);
    leaf.plate(p+V{-.054,0,.012},{.028,.213,.092},bronze,.009);
    leaf.plate(p+V{-.071,0,.026},{.018,.16,.045},sheet);
    leaf.text(live?"PRACTICE":"SPARES",p+V{-.082,0,.026},.021,iron,.78);
    leaf.line({p+V{-.056,-.089,-.027},p+V{-.123,-.082,-.025},p+V{-.123,.082,-.025},
               p+V{-.056,.089,-.027}},.015,brass);
    if(live)for(int i=0;i<2;++i)for(int j=-2;j<=2;++j){
        V ball=p+V{.122+i*.17,.168*j,.049};
        leaf.orb(ball,ballR,loops[(j+i+4)%3],15);
        leaf.ring(ball,aim(.44*j),ballR,.0021,tone(loops[(j+i+4)%3],.72),15);
    }
}
void ballTray(Mill& m,Room r,V p){
    drawer(m,p,1.09,.58,petrol,true);
    if(r!=Room::Workshop){
        m.plate(p+V{.343,0,-.396},{.63,1.18,.554},petrol,.019);
        m.plate(p+V{.343,0,.172},{.71,1.2,.091},walnut,.012);
        supply(m,p+V{.32,-.33,.22});
    }
}
void locker(Mill& m,V p,int rows,int cols,Ink skin){
    double w=.468*cols+.09,h=.242*rows+.17;
    m.plate(p+Z*h*.5,{.52,w,h},tone(skin,.77),.022);
    m.plate(p+Z*(h-.022),{.566,w+.038,.058},skin,.012);
    for(int i=0;i<rows;++i)for(int j=0;j<cols;++j){
        V q=p+V{-.281,.468*(.5+j-cols*.5),.2+.242*i};
        m.plate(q,{.038,.451,.223},tone(skin,.89+.23*noise(j+i*31)),.006);
        m.plate(q-X*.026,{.014,.164,.073},brass,.003);
        m.plate(q-X*.034+Z*.008,{.007,.136,.041},sheet);
        m.plate(q-X*.044-Z*.025,{.036,.181,.021},bronze);
        if(m.detail>1)m.text(std::to_string(10*i+j+11),q-X*.039+Z*.008,.024,dark);
    }
}
void bollard(Mill& m,V p,double z){
    V foot{p.x,p.y,z};
    m.lathe(foot,p+Z*.076,{{0,0},{0,.112},{.073,.112},{.087,.092},{.112,.065},
           {.21,.065},{.24,.044},{.75,.044},{.78,.052},{.83,.051},{.87,.061},
           {.94,.056},{1,.029},{1,0}},brass,m.detail?24:10);
    for(int i=0;i<4;++i)m.bolt(foot+aim(i*pi*.5)*.082+Z*.031,Z,.01,bronze);
    m.ring(p-Z*.053,Z,.046,.005,bronze,18);
}
void cart(Mill& m,Room r){
    auto rolling=m.newPart("Maintenance cart", [r](const Cue& c){
        double q=c.play.clock.cart;
        V p=r==Room::Press?trolley(q):r==Room::Flood?truck(q):V{4.14+1.69*ease(q),-2.54,0};
        return Transform{p};
    });
    for(double k:{-.5,.5})for(double j:{-.5,.5}){
        V hub{k*.79,j*.59,.109};
        rolling.tube(hub-Y*.037,hub+Y*.037,.112,black,14);
        rolling.tube(hub-Y*.044,hub+Y*.044,.065,steel,10);
        rolling.plate(hub+Z*.069,{.061,.032,.168},bronze);
        rolling.plate(hub+Z*.434,{.046,.046,.653},iron);
    }
    for(int shelf=0;shelf<2;++shelf){
        V a{0,0,.229+.521*shelf};
        rolling.plate(a,{1.015,.764,.037},iron,.007);
        for(double k:{-.5,.5}){
            rolling.plate(a+Y*k*.744+Z*.045,{1.015,.026,.103},jade);
            rolling.plate(a+X*k*.995+Z*.045,{.035,.767,.116},teal);
        }
    }
    toolbox(rolling,{.07,0,.254},red);
    rolling.line({{-.42,-.315,.73},{-.49,-.315,1.},{-.49,.315,1.},{-.42,.315,.73}},.028,bronze);
    if(r==Room::Flood){
        for(double k:{-1.,1.}){
            rolling.tube({0,k*.31,.76},{0,k*.6,.999},.048,iron);
            bollard(rolling,{0,k*.6,1.34},.985);
        }
        auto latch=rolling.newPart("Foot latch",[](const Cue& c){
            return Transform{truck(c.play.clock.cart)}*about({-.51,0,.26},Y,c.p().locked?-.74:0.);
        });
        latch.plate({-.59,0,.26},{.2,.265,.049},hazard,.008);
    } else {
        for(int i=0;i<4;++i)rolling.tube({.18,-.19+i*.12,.77},{.18,-.2+i*.12,.96},.05,i%2?steel:bronze);
    }
}
namespace {
void benchTools(Mill& m,V at){
    auto tray=m.offset(at);
    tray.plate({0,0,.012},{.18,.24,.019},zinc,.005);
    for(double s:{-1.,1.}){
        tray.plate({.086*s,0,.028},{.009,.24,.051},iron);
        tray.plate({0,.116*s,.028},{.168,.009,.05},zinc);
    }
    for(int i=0;i<15;++i){
        V a{(noise(12+i)-.5)*.105,(noise(45+i)-.5)*.163,.027+.01*(i%3)};
        V b=a+aim(2*pi*noise(i*17))*.024;
        tray.tube(a,b,.004,iron,6);
        tray.bolt(b,(b-a).unit(),.009,i%2?brass:zinc);
    }
}
void controlBank(Mill& m,V p){
    m.plate(p+Z*.344,{.52,1.16,.688},petrol,.026);
    brassFrame(m,p+V{-.263,0,.36},{.028,1.114,.598},iron);
    for(int j=-1;j<=1;++j){
        gauge(m,p+V{-.316,.332*j,.465},.12,.5+.37*j);
        for(double k:{-.5,.5}){
            V a=p+V{-.306,j*.332+k*.125,.195};
            tap(m,a,.033,k<0?black:red);
            m.orb(a+Z*.082,.016,k<0?mint:ember,8);
        }
    }
}
}
void atelier(Mill& m){
    station(m,{3.83,0,0},3.54,1.42,petrol);
    ballTray(m,Room::Workshop,{3.09,-.53,.69});
    drawer(m,{3.09,.62,.69},1.071,.47,jade,false);
    auto fuse=m.newPart("Ceramic fuse",[](const Cue& q){return hide(q.p().fuse);});
    fuse.tube({3.018,.751,.767},{3.018,.49,.767},.023,cream);
    for(double y:{.49,.749})fuse.tube({3.018,y-.019,.767},{3.018,y+.019,.767},.028,brass);
    auto cat=pairFor(Rig::Bench);
    bollard(m,cat.a,.96);bollard(m,cat.b,.96);
    auto reel=m.newPart("Practice loop dispenser",[](const Cue& q){return about({3.39,-1.19,.96},Z,q.p().reel?.54:0.);});
    supply(reel,{3.39,-1.19,.96});
    loopSpool(m,{3.77,-1.315,.96},.097,.195,berry);
    loopSpool(m,{3.903,-1.54,.96},.079,.153,azure);
    teacup(m,{3.66,-1.529,.961});
    vise(m,{4.197,1.197,.966});
    benchTools(m,{3.343,-.765,.961});benchTools(m,{4.18,-1.46,.963});
    articulated(m,{3.45,1.23,.961});
    for(int j=0;j<9;++j){
        auto b=m.offset({3.764+.04*std::sin(j),.997+.031*j,.972+.008*j},spin(X,.06*j));
        b.ring({},Z,.064+.008*(j%4),.0054,loops[j%3],17);
    }
    V radio{3.74,1.56,1.13};
    m.plate(radio,{.24,.343,.306},walnut,.017);
    m.plate(radio-X*.127,{.017,.31,.265},bronze,.008);
    for(int j=0;j<8;++j)m.plate(radio+V{-.14,-.063,.021*j-.047},{.009,.103,.011},black);
    tap(m,radio+V{-.142,.072,-.035},.037,black);
    m.tube(radio+V{0,.091,.124},radio+V{.14,.126,.54},.0045,steel,6);
    auto lamp=m.newPart("Tuned radio",[](const Cue& q){return hide(!q.p().radio);});
    lamp.plate(radio+V{-.139,.063,.063},{.012,.101,.041},mint);
    for(int i=0;i<4;++i)m.plate(radio+V{-.15,.031+i*.022,.065},{.004,.008,.028},dark);
    cart(m,Room::Workshop);
    m.stripe({2.536,0,.007},-Y,X,1.83,.18,hazard,.201);
    auto pack=m.offset({4.98,-4.3,.0},spin(Z,-pi*.5));
    station(pack,{0,0,0},3.125,.83,jade);
    wrenches(pack,{.246,0,1.71},2.59);
    controlBank(pack,{0,-.834,.96});toolbox(pack,{0,.47,.96},red);
    hammer(pack,{-.22,.81,.989});
    loopSpool(pack,{-.18,.01,.962},.077,.166,berry);
    locker(m,{8.35,3.91,0},9,3,petrol);
    locker(m,{8.96,-3.695,0},7,4,jade);
    label(m,{3.048,-1.399,.692},"B / 02",.062,cream);
    m.light({3.56,-1.45,2.04},0xffc891,147.,2.66,{0,.4,-1.},54.,true);
}
}
