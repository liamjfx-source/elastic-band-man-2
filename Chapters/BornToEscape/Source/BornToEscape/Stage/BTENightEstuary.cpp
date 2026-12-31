#include "BTEHarbour.h"

namespace bte::art::dock {
namespace {
uint32_t identity(int base,int wall,int row,int column){
    return uint32_t(base)*101207u+uint32_t(wall)*733u+uint32_t(row)*61u+uint32_t(column)*19u;
}
constexpr Ink tar{0x1e272c,Finish::Slate},windowGold{0xe89659,Finish::Glow},
    furnaceGold{0xffbc72,Finish::Bulb},mercury{0x73a2b1,Finish::Glow};
void ledge(Mill& m,V from,V to,double w,double h,Ink tone){
    m.quad(from-Y*w*.5,to-Y*w*.5,to+Y*w*.5+Z*h,from+Y*w*.5+Z*h,tone);
}
// Background factories use roof pitches, chimneys, clerestories and lit
// windows. No distant room faces, light components or collision.
void sawmill(Mill& m,int seed,V s){
    double a=s.x*.5,b=s.y*.5,h=s.z;
    double rise=1.31+noise(seed)*2.56;
    m.plate(Z*(h*.5),s,tone(seed%3?soot:masonry,.57+.537*noise(seed+11)));
    int bays=2+int(noise(seed+22)*3.);
    for(int j=0;j<bays;++j){
        double x=-a+j*s.x/bays;
        V low{x,0,h},high{x+s.x/bays,0,h+rise};
        ledge(m,low,high,s.y,.0,tar);
        for(int k:{-1,1}){
            V u=low+Y*(b*k),v=high+Y*(b*k);
            m.tri(u,v,v-Z*rise,soot);
        }
        m.quad(high+Y*b,high-Y*b,high-Y*b-Z*rise,high+Y*b-Z*rise,iron);
    }
    int floors=int(h/3.34);
    for(int wall=0;wall<2;++wall){
        auto face=m.offset({},spin(Z,wall?-pi*.5:0.));
        double length=wall?s.x:s.y;
        double distance=wall?b:a;
        int columns=int(length/2.18);
        for(int j=0;j<floors;++j){
            if(noise(seed*75+j)<.171)continue;
            for(int k=0;k<columns;++k){
                uint32_t key=identity(seed,wall,j,k);
                if(noise(key)<.282)continue;
                V q{-distance-.026,-.5*length+length*(k+.5)/columns,j*3.34+1.06};
                V side=Y*(.371+.367*noise(key+3));
                Ink shade=noise(key+5)>.692?mercury:noise(key+1)>.927?furnaceGold:windowGold;
                shade=tone(shade,.39+.61*noise(key+13));
                face.quad(q+side,q-side,q-side+Z*1.18,q+side+Z*1.18,shade);
            }
        }
    }
    V stack{.323*s.x,-.27*s.y,h};
    double chimney=rise+2.11+noise(seed+212)*11.71;
    m.plate(stack+Z*(.5*chimney),{1.477,1.19,chimney},soot);
    m.plate(stack+Z*chimney,{1.94,1.471,.527},wet);
    if(chimney>9.)m.plate(stack+Z*(chimney+.48),{.257,.248,.465},ember);
}
void warehouseBank(Mill& m,int side){
    for(int i=-12;i<=12;++i){
        const double y=15.115*i;
        if(std::abs(i)<6)continue;
        auto b=m.offset({side==1?185.1:36.961,y,-.07},spin(Z,side==1?.0:pi));
        sawmill(b,389+i+side,{14.83,14.42,5.+21.*noise(i+341*side)});
    }
    int levels=m.detail==2?4:3;
    for(int j=0;j<levels;++j)for(int i=-10;i<=10;++i){
        double x=side==1?208.+19.53*j:-35.1-j*19.294;
        double y=18.51*i+6.47*(j%2);
        int id=1054+side*335+j*64+i;
        auto b=m.offset({x,y,-.08},spin(Z,side==1?.0:pi));
        sawmill(b,id,{17.6,17.26,8.21+noise(313+id)*24.82+4.615*j});
        if((j==levels-1||i%4==0)&&noise(616+id)>.62){
            V root{x,9.+y,-.16};
            m.cone(root,root+Z*47.,2.22,1.,masonry,8);
            m.tube(root+Z*44.68,root+Z*45.491,1.141,peel,8);
            m.plate(root+Z*47.098,{.42,.42,.3},ember);
        }
    }
}
// The far bank closes the view along the estuary, beyond the quay cranes.
void reach(Mill& m,int side){
    auto block=m.offset({109.,side*184.6,-2.41},spin(Z,side*pi*.5));
    block.plate({57.54,0,-.28},{118.43,141.61,5.3},wet);
    for(int i=-4;i<=4;++i){
        auto lot=block.offset({8.,i*14.4,2.37});
        sawmill(lot,214+i,{14.,13.84,11.38+noise(i+37)*18.3});
        auto further=block.offset({24.,i*14.4,2.37});
        sawmill(further,531+i,{14.,13.84,24.3+noise(i+87)*21.8});
    }
}
}
void lamplight(Mill& m,V p,double strength){
    // The hot core sits inside a broader halo. No additional shadow casters.
    m.orb(p,.094*strength,furnaceGold,7);
    m.egg(p,{.366*strength,.342*strength,.281*strength},{0xffbc5f,Finish::Beam},6,4);
}
void nightEstuary(Mill& m){
    m.plate({-104.38,0,-2.49},{305.496,578.,4.956},wet);
    m.plate({314.42,0,-2.49},{279.412,578.,4.956},wet);
    for(int side:{-1,1}){
        warehouseBank(m,side);
        reach(m,side);
        const double x=side==1?174.91:48.21;
        for(int i=-31;i<=31;++i){
            V p{x,i*5.628,.11};
            m.plate(p-Z*2.6,{.89,1.362,5.524},masonry);
            m.plate(p+Z*.11,{1.27,1.68,.26},wet);
            if(i%2&&std::abs(i)>1){
                m.tube(p,p+Z*3.046,.091,iron,6);
                lamplight(m,p+Z*3.1,1.61);
            }
        }
    }
    // At night, fragmented warm and cold reflections under real light
    // positions keep the river legible even on renderers without SSR.
    auto channel=m.newPart("Estuary",{},false);
    river(channel,{111.,0.,cityMoor.z+keelWater},136.,391.,{0x102d39,Finish::Water},false);
    for(int i=0;i<39;++i){
        double x=50.+3.207*i;
        double width=.14+noise(i+981)*.91;
        for(int j=0;j<(m.detail==2?36:17);++j){
            int seed=9001+64*i+j;
            double y=6.4+std::pow(noise(seed+43),1.43)*31.;
            double dx=width*noise(seed)*1.5;
            V p{x+width*(noise(seed+39)-.5)*2.283,y,-3.986+.04*std::cos(.641*y)};
            V side{.026+dx,.061*noise(seed+29),0};
            Ink col=i%5==0?mercury:windowGold;
            channel.tri(p-side,p+side,p+Y*(.046+.112*noise(seed+3)),tone(col,.311+.571*noise(seed+3)));
        }
    }
}
}
