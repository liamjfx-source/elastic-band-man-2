#include "BTECast.h"
namespace bte::art::cast {
namespace {
constexpr Ink wool[]={{0x59404c,Finish::Cloth},{0x205354,Finish::Cloth},{0x253a5a,Finish::Cloth},
    {0x3f3734,Finish::Cloth},{0x542532,Finish::Cloth},{0x244656,Finish::Cloth},
    {0x725234,Finish::Cloth},{0x32716a,Finish::Cloth},{0x343a43,Finish::Cloth}};
constexpr Ink plaid[]={{0x893624,Finish::Cloth},{0x196864,Finish::Cloth},{0xb5b29c,Finish::Cloth},
    {0x223852,Finish::Cloth},{0x603052,Finish::Cloth}};
constexpr Ink complexions[]={beech,terra,fair,{0xe3ad93,Finish::Skin},{0x8d5e4a,Finish::Skin},
    {0xb77b56,Finish::Skin},{0x653f30,Finish::Skin},{0xd79b74,Finish::Skin}};
void umbrella(Mill& m,V base,Ink c,int level){
    V tip=base+V{.028,.0,.611};
    m.tube(base-Z*.23,tip+Z*.055,.012,iron,6);
    int n=8;
    for(int i=0;i<n;++i){
        double a=2*pi*i/n;
        auto patch=[&](double u,double v){
            double d=2.*pi*u/n;
            return tip+aim(a+d)*(.023+.57*v)-Z*(.21*v*v-.057*v*std::sin(pi*u));
        };
        m.cloth(level==2?6:2,level?4:2,.42,.59,i%2?c:tone(c,.86),patch);
        if(level==2)m.line({patch(0,0),patch(0,.35),patch(0,.62),patch(0,1)},.004,tone(c,.47),4);
    }
}
void board(Mill& m,V p,int i){
    m.tube(p-Z*.63,p+Z*.166,.018,oak,7);
    V q=p+Z*.334;
    m.plate(q,{.036,.729,.514},i%2?sheet:Ink{0xc6986b,Finish::Paper},.005);
    constexpr const char* a[]={"LET","FREE","HE IS","BRING","WE SAW"};
    constexpr const char* b[]={"HIM GO","001","ALIVE","HIM OUT","THE WAVE"};
    m.text(a[i%5],q+V{-.02,0,.103},.124,dark,.801);
    m.text(b[i%5],q+V{-.02,0,-.071},.119,i%3?dark:red,.78);
    m.bend(q+V{-.02,-.285,-.187},q+V{-.022,.011,-.154},q+V{-.02,.272,-.166},.008,red);
}
void crowdHead(Mill& m,Ink skin,Ink hair,int id,int level){
    m.egg({0,0,0},{.108,.092,.143},skin,level?11:7,level?8:4);
    if(level){
        m.egg({-.096,0,-.021},{.037,.021,.025},skin,7,4);
        m.egg({-.097,0,-.061},{.012,.036,.022},tone(umber,.52),7,5);
        for(double k:{-1.,1.}){
            m.egg({-.098,.04*k,.012},{.013,.009,.011},umber,7,4);
            m.bend({-.109,.018*k,.032},{-.114,.042*k,.043},{-.07,.071*k,.029},.007,hair,5);
            m.egg({.02,.097*k,-.008},{.017,.012,.034},skin,7,4);
            if(id%3==0)m.egg({.037,.094*k,-.063},{.084,.041,.147},hair,8,6);
        }
    }
    if(id%4==0){
        m.egg({.043,0,.029},{.114,.128,.169},wool[(id+3)%9],level?13:7,7);
        if(level)m.ring({-.024,0,0},X,.135,.021,plaid[id%5],13);
    }else{
        m.egg({.023,0,.072},{.117,.11,.097},hair,level?12:7,6);
        if(level&&id%3==1){
            m.ring({0,0,.072},Z,.11,.021,hair,14);
            m.orb({.035,0,.176},.043,hair,8);
        }
    }
}
}
void ensemble(Mill& m,int id,int lod,double gesture,bool police){
    int n=lod?8:5;
    Ink skin=complexions[id%8],coat=police?navy:wool[id%9],trim=plaid[(id/3)%5];
    double sign=(id%2?1.:-1.);
    if(!police&&id%13==1)coat={0x863930,Finish::Lacquer};
    bool hasUmbrella=id%7==2&&!police,poster=id%9==3&&!hasUmbrella&&!police;
    auto limb=[&](V from,V via,V to,double r,Ink color){
        m.line({from,via,to},r,color,n);
    };
    for(int k:{-1,1}){
        V foot{k*.08,.147*k,.1};
        limb({0,k*.112,.946},{-.043+.064*k,k*.13,.498},foot,.086,navy);
        m.egg(foot-X*.061-Z*.042,{.144,.071,.065},black,7,4);
    }
    m.egg({0,0,1.128},{.188,.249,.427},coat,lod==2?13:7,lod?10:6);
    m.cone({0,0,.69},{0,0,1.038},.205,.175,coat,n);
    m.tube(Z*1.423,Z*1.61,.079,skin,n);
    if(lod){
        m.ring(Z*1.441,Z,.131,.043,trim,14);
        m.line({{-.13,.081,1.442},{-.196,.137,1.204},{-.191,.162,.994}},.037,trim,7);
        m.line({{-.184,0,.73},{-.192,0,1.216},{-.16,0,1.47}},.004,black,4);
        if(police){
            m.plate({-.167,0,1.183},{.063,.414,.284},hazard);
            m.text("POLICE",{-.202,0,1.197},.064,black,.77);
        }
    }
    auto head=m.offset({-.033,0,1.637},spin(Z,sign*(.073+.152*noise(id+3))));
    crowdHead(head,skin,police?navy:id%3==1?trim:id%5?salt:umber,id,lod);
    for(int i:{-1,1}){
        double h=(i==sign&&hasUmbrella)?.66:(i==sign&&poster)?.787:police?.132:gesture;
        V a{0,.211*i,1.377},b{-.112,.361*i,1.02+.511*h};
        V c{-.247,(.226+.267*h)*i,.923+1.034*h};
        if(i==sign&&(hasUmbrella||poster))c={-.303,.295*i,1.61};
        limb(a,b,c,.079,coat);
        m.egg(c,{.061,.044,.091},skin,n,4);
        if(hasUmbrella&&i==sign)umbrella(m,c,trim,lod);
        else if(poster&&i==sign)board(m,c,id/9);
        else if(i==sign&&gesture>.72&&id%3==0)signal(m,c,.21,true);
        if(lod>1){
            m.orb(a,.092,coat,8);
            m.ring(blend(b,c,.87),c-b,.08,.009,trim,9);
            for(int j=0;j<4;++j){
                V d=c+V{-.016,(j-1.5)*.016,.023};
                m.tube(d,d+V{-.045,.014*(j-1),.072},.009,skin,6);
            }
        }
    }
}
}
namespace bte::art {
namespace {
void lanterns(Mill& m,bool live){
    for(int side:{-1,1}){
        for(int k=0;k<3;++k){
            V p{15.37+.35*k,side*(2.48+k*.534),2.271+.121*k};
            auto beam=m.newPart("Freedom signal",[p,live](const Cue& c){
                double time=live?c.t-30.15:c.t;
                auto light=torches(time,c.calm);
                if(live&&c.t<27.9)return hide(true);
                // Clear the body of the person holding the light, rotate about their hand.
                double swing=blend(-.31,.31,light.x);
                return about(p,Z,swing)*about(p,Y,.124+.023*light.intensity)*
                       Transform{p*(1.-light.intensity),{},light.intensity};
            },false);
            beam.tube(p,p-X*.17,.099,white,10);
            beam.egg(p-X*.211,{.129,.238,.238},{0xffe2a6,Finish::Beam},9,6);
            beam.cone(p-X*.15,p-X*21.,.061,.866,{0xffebb2,Finish::Beam},14);
            beam.cone(p-X*.19,p-X*14.3,.073,.362,{0xffe5bb,Finish::Beam},9);
            beam.cone(p-X*.193,p-X*11.73,.061,.191,{0xfff6ca,Finish::Beam},9);
            if(k==1)beam.light(p-X*.156,0xffedb9,620.,14.73,-X,11.);
            m.tube(p+X*.121,p,.058,dark,9);
            m.tube(p+X*.103,p+X*.103-Z*p.z,.024,iron,8);
        }
    }
}
void linen(Mill& m,bool studio){
    auto canvas=m.newPart("Freedom Bridge banner",[studio](const Cue& c){
        if(studio&&c.t<26.86)return hide(true);
        double up=studio?c.film.linen:1.;
        return Transform{Z*((1.-up)*-1.27+(studio?.0:1.61))};
    });
    auto wall=canvas.offset({17.45,0,2.192});
    auto ripples=[](double u,double v){
        double x=.027*std::cos(u*31.+v*.57)+.035*std::sin(14.*u-1.36*v);
        return V{x,4.862*(u-.5),1.481*(v-.5)+.099*std::pow(2.*(u-.5),2.)};
    };
    wall.cloth(73,18,4.862,1.48,{0xf5dfab,Finish::Cloth},ripples);
    for(int k:{-1,1}){
        V end{0,k*2.396,0};
        wall.tube(end-Z*.669,end+Z*.846,.031,oak);
        for(int i=0;i<8;++i)wall.ring(end+Z*(.214*i-.643),X,.027,.005,bronze,9);
        m.tube({17.45,2.397*k,0},{17.45,2.397*k,studio?3.11:4.65},.035,oak);
    }
    // All letters are authored strokes. Place each on its own tangent along the fabric.
    auto type=[&](std::string_view message,double z,double h,Ink ink,double weight){
        double pitch=h*(8.6/9.)*weight;
        for(size_t i=0;i<message.size();++i){
            double u=.5+(double(i)-.5*double(message.size()-1))*pitch/4.862;
            auto p=ripples(u,z/1.481+.5);
            V slopeY=(ripples(u+.007,z/1.481+.5)-ripples(u-.007,z/1.481+.5)).unit();
            wall.type(message.substr(i,1),p-X*.018,slopeY,Z,h,ink,weight);
        }
    };
    type("ELASTIC BAND MAN",.428,.274,dark,.914);
    type("FOLLOW THE LIGHTS",.002,.354,red,.747);
    type("WE'LL GET YOU OUT",-.445,.271,petrol,.92);
    std::vector<V> stitch;
    for(int j=0;j<80;++j)stitch.push_back(ripples(double(j)/79.,.075)-X*.005);
    wall.line(stitch,.005,red,5);
    m.light({15.859,0,studio?3.73:4.96},0xffd695,249.,4.16,{.911,0,-.62},55.);
}
}
void parade(Mill& m,bool studio){
    // 22 rows of 10 adults, offset and dressed individually. Tier changes
    // reduce topology behind the first rows. The crowd count stays fixed.
    for(int side:{-1,1})for(int stripe=0;stripe<3;++stripe){
        auto section=m.newPart("Crowd",[stripe,side,studio](const Cue& c){
            double pulse=c.calm?0.:.017*std::sin(c.t*2.2+stripe+side*.74);
            double shift=studio?0.:1.12*ease(c.play.clock.crowd);
            return Transform{{0,side*(shift+pulse),0}};
        });
        for(int j=stripe;j<22;j+=3)for(int i=0;i<5;++i){
            int id=1+(side>0?110:0)+5*j+i;
            double x=14.88+.886*j+.21*noise(id+318),y=.552+.853*i+.279*noise(id+454);
            if(studio&&j<5)y+=.489;
            if(studio&&j<4&&y<2.49)y+=1.346;
            if(!studio&&j<9&&y<1.03)y+=.559;
            // Leave Arthur and the ramp to the near-side berth in the clear.
            if(x>20.7&&x<26.4&&side>0&&(y<3.09||(!studio&&x>22.43)))x+=15.862;
            double a=side*(.15+noise(id)*.624);
            auto group=section.offset({x,side*y,0},spin(Z,a),.888+.161*noise(id*56+5));
            int lod=j<(m.detail==2?2:1)?2:j<(m.detail==2?6:3)?1:0;
            cast::ensemble(group,id,lod,noise(29+id)>.32?.671+.24*noise(id+71):.202);
        }
    }
    if(!studio){
        for(int side:{-1,1}){
            auto close=m.newPart("They close ranks",[side](const Cue& c){
                if(!c.p().joined)return Transform{{0,side*.155,0}};
                double open=ease(c.play.clock.crowd);
                double passed=ramp(c.play.pos.x,19.64,20.94);
                return Transform{{0,side*(1.612*open*(1.-passed)-.078*passed),0}};
            });
            for(int i=0;i<2;++i){
                auto person=close.offset({15.47+.331*i,side*(.45+.608*i),0},spin(Z,side*.48));
                cast::ensemble(person,435+i+(side>0?8:0),2,.811);
            }
        }
    }
}
void protest(Mill& m,bool studio){
    parade(m,studio);
    lanterns(m,studio);linen(m,studio);
    if(studio)cast::presenter(m);
    cast::arthur(m,studio);
}
void audience(Mill& m,const World& w){
    auto& s=w.state();double now=s.clock.elapsed;
    if(!s.p.met){
        auto sig=torches(now,w.options.lowerMotion);
        for(int k:{-1,1}){
            V p=pairFor(Rig::Rail).a;p.y=1.32*k;
            m.ring(p+Z*.114,Z,.155+.038*sig.x,.011,white,19);
        }
    }
    if(!s.p.joined||s.clock.wave>=3.9||s.p.met||w.options.lowerMotion)return;
    for(int j=0;j<21;++j){
        double v=s.clock.wave*2.11+noise(j+191)*2.;
        V p{14.2+noise(181+j)*2.9,(j%2?1.:-1.)*(1.7+noise(j+43))*(1.-v*.043),
            1.71+v-v*v*.249};
        if(p.z>.032)m.offset(p,spin(X,v*2.)).plate({},{.027,.092,.01},j%2?hazard:mint);
    }
}
}
