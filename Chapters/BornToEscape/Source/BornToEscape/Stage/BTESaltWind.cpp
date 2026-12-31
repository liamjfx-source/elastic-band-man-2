#include "BTECove.h"
namespace bte::art::cove {
void crown(Mill& m,V centre,V r,int id,bool near){
    // Broken, asymmetric pads of needles. Outer clusters silhouette against the sky.
    // Needles break the outline at head height. The ridge canopy is
    // represented by irregular, overlapping tufts on both quality tiers.
    const bool compact=m.detail==1;
    int count=near?(compact?15:30):(compact?5:9);
    for(int i=0;i<count;++i){
        double q=(i+.2)/count,a=q*count*2.394;
        int seed=131*id+i;
        double x=std::cos(a)*std::sqrt(q),y=std::sin(a)*std::sqrt(q);
        V off{x*r.x,y*r.y,(.489-q*.725+.244*noise(seed))*r.z};
        Ink hue=tone(i%5?needles:moss,.817+.421*noise(seed+3)-.121*q);
        double er=near?(compact?.51:.425):(compact?.73:.58);
        m.egg(centre+off,{r.x*er,r.y*er,r.z*(.41+.201*noise(seed+28))},hue,near?(compact?6:7):5,near?(compact?4:5):3);
        for(int j=0;j<(near?(compact?5:10):(compact?1:2));++j){
            V outward=aim(a+.21*j,.04+.731*noise(seed*151+j));
            V pt=centre+off+outward*(r.x*.267);
            V d=Y.spun(.531*i+j)*r.y*.099;
            V tip=pt+outward*(r.x*(.241+.196*noise(seed+j+4)));
            m.tri(pt-d,tip,pt+d,tone(hue,.966+.433*noise(seed+j+854)));
            if(near&&j%2==0)m.tri(pt+Z*.073,pt-Z*.057,tip,tone(hue,1.18));
        }
    }
}
void pineTree(Mill& m,V at,double size,int seed,bool close){
    auto t=m.offset(at,spin(Z,noise(seed)*.545-.253),size);
    V low{},top{};
    constexpr int levels=8;
    double rate=close?1.:.75;
    for(int j=0;j<levels;++j){
        double q=(j+1.)/levels;
        top={-.98*q*q+.34*std::sin(q*6.3),.376*std::cos(4.27*q)-.376,6.321*q};
        double rad=.369-.327*q;
        t.cone(low,top,rad+.041,rad,tone(bark,.683+.211*q+.131*noise(seed+37+j)),close?13:7);
        if(close&&m.detail==2)for(int i=0;i<9;++i){
            V dir=aim(i*pi/4.5+q);
            t.bar(low+dir*(rad+.041),top+dir*rad,.019,.024,tone(bark,.57+.68*noise(seed+41*i)));
        }
        if(j>=3){
            if(!close&&m.detail==1&&j%2==0){low=top;continue;}
            for(int k=0;k<(close?3:2);++k){
                double n=j+k*57+seed*.183;
                V d=aim(2.415*j+k*2.87,.07+noise(467+int(n))*.36);
                double len=(.515+2.16*(1-q)+noise(11+int(n))*.79)*rate;
                V branch=top+d*len-X*.306,mid=blend(top,branch,.53)-Z*.131;
                t.cone(top,mid,.087,.06,bark,7);t.cone(mid,branch,.065,.027,bark,6);
                if(close){
                    t.cone(mid,branch+Y*.576-Z*.123,.042,.017,bark,6);
                    for(int l:{-1,1})t.tube(mid,mid+V{-.194,.618*l,.22},.035,bark,6);
                }
                double width=(.68+noise(219+int(n))*.413)*(m.detail==1&&!close?1.2:1.);
                crown(t,branch+Z*.136,{width,.826*width,.52*width},14+int(n),close);
            }
        }
        low=top;
    }
    if(close)for(int i=0;i<8;++i){
        V d=aim(i*.782);
        t.cone(Z*.438+d*.11,d*1.181-Z*.11,.238,.051,bark,8);
    }
}
void velvet(Mill& m,V p,int seed,int count){
    for(int k=0;k<count;++k){
        double d=std::sqrt(noise(k+seed+43)),a=k*2.391;
        V foot=p+aim(a)*d*.593;
        double h=.107+.228*noise(seed*53+k);
        V tip=foot+Z*h+aim(a)*.111;
        V cross=aim(a+pi*.5)*.042;
        Ink leaf=tone(k%3?moss:lichen,.68+noise(k+seed)*.585);
        m.tri(foot-cross,foot+cross,tip,leaf);
        m.tri(foot-cross,tip,foot+Z*h*.54,leaf);
        if(k%(m.detail==1?16:8)==0){
            V head=tip+Z*.035;
            m.egg(head,{.046,.048,.031},k%16?bunting:linen,6,3);
            m.orb(head+Z*.025,.018,k%16?linen:hazard,5);
        }
    }
}
void field(Mill& m){
    int clumps=m.detail>1?301:123;
    for(int i=0;i<clumps;++i){
        V p{10.431+noise(191+i)*28.47,29.74*noise(i*37)-14.942,0};
        if(!ashore(p)||p.x<11.02+.018*p.y*p.y||std::abs(p.y)<1.273||plot(p,true))continue;
        velvet(m,p,i+77,31);
    }
    for(int i=0;i<28;++i){
        V root{12.18+7.497*noise(i+148),i%2?5.11+noise(i+53)*.591:-5.041-noise(i+23)*1.43,.014};
        if(horizontal(root,woodPile[3])<.66||horizontal(root,woodPile[4])<.71)continue;
        velvet(m,root,171+i,37);
    }
    // Curved blades leave the construction preview readable.
    for(int i=0;i<(m.detail>1?7506:2856);++i){
        V p{10.283+noise(921+i)*28.963,31.*noise(1473+i)-15.5,.011};
        if(!ashore(p)||p.x<11.+.018*p.y*p.y||footprint(p,17.6,-2.631,5.82,4.08)||
           (std::abs(p.y)<1.1&&p.x<16))continue;
        V right=aim(i*.364)*(.017+.021*noise(i+97));
        m.tri(p-right,p+right,p+Z*(.039+.153*noise(i+133))+X*.034,
              tone(moss,.66+.69*noise(i+329)));
    }
    for(int j=0;j<5;++j){
        auto p=grove[j];
        pineTree(m,p-Z*.067,j==0?1.46:1.041,781+j,j<2);
        for(int k=0;k<4;++k)velvet(m,p+aim(k*1.6)*.761,83+j*4+k,41);
    }
}
namespace {
V glide(int i,double t,bool near,double q){
    double a=t*(.247+.014*i)+i*2.286;
    double r=4.136+2.19*i;
    if(near)return V{-5.92,3.719,8.672}+aim(a)*r+V{0,0,std::sin(a*1.86)*1.36};
    return boatAt(q)+V{1.191+i*1.112,0,2.754+.43*i}+aim(a)*r+Z*std::sin(a+.83);
}
}
void seaBirds(Mill& m,bool sailing){
    for(int i=0;i<(m.detail>1?7:4);++i){
        auto driver=[i,sailing](const Cue& c){
            double t=c.calm?.513:c.t;
            return Transform{glide(i,t,!sailing,c.play.clock.travel),
                  spin(Z,t*(.247+.014*i)+i*2.286+pi*.5)};
        };
        auto gull=m.newPart("Herring gull",driver);
        gull.egg({},{.179,.063,.077},linen,12,7);
        gull.orb({.126,0,.091},.058,cream,9);
        gull.cone({.154,0,.087},{.255,0,.064},.023,.003,hazard,7);
        gull.tri({-.104,0,.026},{-.233,.082,.037},{-.243,-.082,.034},linen);
        for(double k:{-1.,1.}){
            auto wing=m.newPart("Feathered wing",[i,driver,k](const Cue& c){
                return driver(c)*about({},X,k*(c.calm?.233:.244+.395*std::sin(c.t*5.394+i)));
            });
            V root{.079,0,.026},joint{.124,k*.213,.117},tip{-.028,.539*k,.137};
            wing.tri(root,joint,root-X*.218,cream);
            wing.quad(root-X*.218,joint,joint-X*.173,root-X*.224,linen);
            wing.tri(joint,tip,joint-X*.177,linen);
            for(int j=0;j<6;++j){
                V pt=blend(tip,joint,.11*j);
                wing.tri(pt,pt-X*(.079+.013*j),pt-Y*.093*k,j<3?dark:linen);
            }
        }
    }
}
void islandClutter(Mill& m){
    field(m);seaBirds(m,false);
    for(int i=0;i<7;++i){
        auto flyer=m.newPart("Butterfly",[i](const Cue& c){
            double q=c.calm?.24:c.t*.88+61.*i;
            V p{13.923+noise(i+64)*5.013+std::sin(q*.743),5.04+.339*std::cos(q*.86+i),
                .649+.224*std::cos(q*1.48)};
            return Transform{p,spin(Z,-q*.817)};
        });
        for(int k:{-1,1}){
            V root{0,.028*k,.022};
            flyer.egg(root,{.024,.022,.01},bunting,6,4);
            flyer.egg(root+X*.024,{.021,.016,.009},linen,6,4);
        }
    }
}
}
