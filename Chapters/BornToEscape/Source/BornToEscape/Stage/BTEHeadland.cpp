#include "BTECove.h"
namespace bte::art::cove {
namespace {
double shelf(double y){return 7.2+.68*std::sin(y*.72)+.018*y*y;}
// Fixed, seeded granite strata. Each crag has a foot below sea level.
double relief(double x,double y){
    const double r=std::hypot(x-17.,y);
    double far=ramp(r,20.,51.);
    double rolling=6.5+3.21*std::sin(x*.17)+3.6*std::cos(y*.19)+1.33*std::sin(y*.56+x*.37);
    return far*std::max(1.3,rolling);
}
void headlands(Mill& m){
    for(int j=0;j<4;++j){
        Ink shade=j%2==0?Ink{0x557271,Finish::Slate}:Ink{0x535e70,Finish::Slate};
        auto at=[=](double u,double v){
            double a=2*pi*(1.-u);
            double range=96.+43.*j+10.*std::sin(a*9.)+6.*std::cos(a*15.+j);
            double h=12+8.*j+11*std::sin(a*6.+j)+8*std::cos(17*a+j)+4.11*std::sin(41*a+j*.7);
            // Cut a shipping lane through the western side of all four
            // ridges. Curved tips hide the waterline near each headland.
            double open=ramp(std::cos(a+.071*j),-.832,-.514);
            double height=blend(-5.,std::max(-4.,h),open);
            double crag=v*(1.-v)*(3.86*std::cos(a*47+j)+2.41*std::sin(a*109+.1*j))*open;
            return aim(a)*(range+v*23.31+crag)+Z*(blend(-7.,height,v)+crag);
        };
        m.cloth(237,7,717,31,shade,at,true);
        for(int i=0;i<137;++i){
            V p=at((i+.5)/137.,1.);
            if(p.z<21.+j*7.)continue;
            V a=at((i-.2)/137.,1.),b=at((i+1.2)/137.,1.);
            m.tri(a+Z*.018,p-p.unit()*(2.14+noise(i)*3.42)-Z*(4.51+noise(i+357)*4.58),b+Z*.091,
                  {0xe3dcd3,Finish::Slate});
        }
    }
}
void shelfPines(Mill& m,bool near){
    // All sizeable trunks and boulders stay outside the playable plot and footpath.
    pineTree(m,{18.19,-17.11,-.248},1.64,416,near);
    pineTree(m,{12.83,17.43,-.221},1.36,161,near);
    for(int i=0;i<(near?47:32);++i){
        double x=9.7+noise(i+355)*41.49,y=(i%2?1.:-1.)*(17.1+noise(i+137)*11.963);
        if(x<shelf(y)+3.)continue;
        V p{x,y,relief(x,y)-.215};
        pineTree(m,p,.63+.67*noise(i+1531),i+9,near&&i<(m.detail==1?2:5));
    }
    for(int i=0;i<22;++i){
        V p{41.29+5.378*noise(i+345),-16.021+i*1.542+noise(i+72),0};
        p.z=relief(p.x,p.y)-.285;
        pineTree(m,p,.49+noise(i+294)*.49,i+623,false);
    }
}
void pier(Mill& m){
    for(int i=0;i<31;++i){
        V p{-.849+.294*i,0,-.055};
        auto b=m.offset(p,spin(Z,(noise(i+124)-.5)*.019));
        b.plate({},{.283,2.91+.126*noise(i),.11},tone(oak,.719+noise(i+7)*.356),.008);
        if(m.detail==2)for(int k:{-1,1})for(double j:{-.09,.09})b.bolt({j,1.307*k,.055},Z,.008,iron);
    }
    for(double k:{-1.,1.}){
        m.plate({3.67,1.262*k,-.215},{9.638,.158,.238},walnut,.019);
        for(int j=0;j<5;++j){
            V at{-.851+j*1.873,k*1.607,0};
            double top=.59+.172*noise(j+94);
            m.cone(at-Z*3.77,at+Z*top,.129,.104,walnut,11);
            m.tube(at+Z*(top-.017),at+Z*top,.106,pine,11);
            for(int i=0;i<4;++i)m.ring(at+Z*(top-.079-.026*i),Z,.109,.014,rope,15);
            if(j<4&&!(j==0&&k>0))cable(m,at+Z*(top-.15),at+V{1.873,0,.49},.368,rope,.019);
            if(j==3)lantern(m,at+Z*(top+.001),.794,true);
        }
    }
    m.type("HOME",V{5.01,0,.004},Y,X,.201,cream);
}
}
void rocks(Mill& m,V p,V e,int seed){
    auto rock=m.offset(p,spin(Z,noise(94+seed)*2.*pi));
    int sides=m.detail?11:7;
    auto loc=[=](int i,double z){
        i=(i+sides)%sides;
        double angle=(i+.29*noise(741+seed+i*17))*2.*pi/sides;
        double r=(.692+.387*noise(seed*33+i))*(1.-.236*std::abs(z)-.249*std::max(0.,z));
        return V{e.x*(r*std::cos(angle)+.12*z),e.y*(r*std::sin(angle)+.082*z),e.z*(z+.347*noise(i+seed+841))};
    };
    for(int i=0;i<sides;++i){
        auto slate=tone(gneiss,.68+.36*noise(i+seed*41));
        for(int j=0;j<4;++j){
            double levels[]={-1.93,-.51,.087,.72,.94};
            V a=loc(i,levels[j]),b=loc(i+1,levels[j]),c=loc(i+1,levels[j+1]),d=loc(i,levels[j+1]);
            rock.quad(a,b,c,d,j==3&&i%3==0?tone(moss,.674):tone(slate,.74+j*.102));
        }
        rock.tri(loc(i,.94),loc(i+1,.94),Z*(1.031*e.z),i%5==0?tone(moss,.748):tone(slate,1.15));
    }
}
void cliffWalk(Mill& m){
    // A rock arch and waterfall silhouette on the far arm of the cove.
    V centre{-17.1,-38.1,-2.89};
    auto arch=m.offset(centre,spin(Z,.49));
    for(int j=0;j<=20;++j){
        double t=j*pi/20;
        V p{7.16*std::cos(t),.52*std::sin(2*t),9.787*std::sin(t)};
        rocks(arch,p,{3.04,3.98,2.433+noise(j)},113+j);
        if(j>4&&j<17)velvet(arch,p+Z*2.49,j+673,27);
    }
    for(int j=0;j<6;++j)rocks(arch,{13.+4.74*j,.32*j,.71*j},{6.88,5.81,9.69},611+j);
    for(int j=0;j<2;++j){
        V spring{17.1+j*4.78,4.15,10.13};
        arch.cloth(18,22,2.061,10.,{0x91cbca,Finish::Foam},[=](double u,double v){
            return spring+V{(u-.5)*(1.624+.41*v),.416*std::sin(u*7.*pi)+v*1.37,-v*v*10.42};
        });
        for(int i=0;i<15;++i)arch.egg(spring+V{noise(92+i)*2.78-1.39,1.56+noise(i),-9.984},
            {.42,.336,.375},tone({0xbad0d0,Finish::Foam},.8+noise(i)*.246),7,4);
    }
    for(int i=0;i<15;++i)rocks(m,{12.757+3.022*i,29.35+std::sin(i*.78)*3.49,.263},
        {3.55,5.26,4.+noise(36+i)*6.174},i+892);
    headlands(m);
}
void beach(Mill& m,bool near){
    int rows=near?(m.detail==1?91:176):(m.detail==1?51:91);
    for(int j=0;j<2;++j){
        double width=j?44.:4.63,start=j?2.78:-1.85;
        // The surface under the actual walking envelope stays exactly level.
        // Cliffs and dunes rise around its edge, sand slopes underwater first.
        auto island=[=](double u,double v){
            double y=v*78.-39.,line=shelf(y);
            double dist=start+u*width;
            double x=line+dist;
            double edge=std::max({0.,x-39.,std::abs(y)-16.});
            double elevation=relief(x,y)*ramp(edge,0.,3.29)+
                std::min(0.,dist)*1.31;
            if(j) elevation+=.011;
            return V{x,y,elevation};
        };
        auto& mesh=m.batch().sections[Finish::Slate];size_t old=mesh.vertices.size();
        m.cloth(m.detail==1?(j?57:15):(j?97:26),rows,width,78.,j?Ink{0x788a42,Finish::Slate}:sand,island);
        for(size_t i=old;i<mesh.vertices.size();++i){
            auto& v=mesh.vertices[i];
            V pos=v.p-m.local.at;
            double x=pos.x,y=pos.y;
            double mottled=.15*std::sin(.86*x+.41*y)+.071*std::cos(4.4*y-x*.39)+.21*noise(uint32_t(i-old));
            Ink base=j?tone(moss,.96):sand;
            double path=std::abs(y-.635*std::sin(.59*x));
            if(j&&path<1.467&&x<16.1)base={0xba965c,Finish::Slate};
            v.rgb=tone(base,.872+mottled).rgb;
        }
    }
    for(int k:{-1,1})for(int j=0;j<16;++j){
        double y=(4.72+j*1.283)*k,x=shelf(y)-1.71-.74*noise(j+91);
        rocks(m,{x,y,-1.719},{.817+noise(j+79),.69+noise(j+73),.377+noise(j+781)},807+j+k);
    }
    pier(m);shelfPines(m,near);
}
}
namespace bte::art {
void coast(Mill& m,bool full){
    cove::beach(m,full);cove::cliffWalk(m);
    if(!full){
        // Retain the actual canopy, sewing, tools, dining corner and title on
        // the approach. Bake in island space before translating animated groups.
        SetPieces firstView;
        Mill arrival(firstView,"Landfall",1);
        cove::shack(arrival);cove::craftTable(arrival);cove::firepit(arrival);cove::newTitle(arrival);
        cove::pineTree(arrival,grove[0]-Z*.067,1.46,781,true);
        cove::pineTree(arrival,grove[3]-Z*.067,1.041,784,false);
        for(int i=0;i<21;++i){
            V border{10.732+noise(142+i)*11.88,(i%2?1.:-1.)*(5.31+noise(77+i)*.631),.013};
            cove::velvet(arrival,border,171+i,25);
        }
        compress(firstView);placeAll(m.parts,std::move(firstView),m.local.at);
    }
}
}
