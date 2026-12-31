#include "BTECast.h"
namespace bte::art::cast {
namespace {
bool mariner(const Look& style){
    return style.role==Role::Arthur||style.role==Role::Steersman;
}
template<size_t N>V sample(const std::array<V,N>& profile,double t){
    double a=clamp(t)*(N-1);
    int i=std::min(int(a),int(N)-2);
    return blend(profile[i],profile[i+1],a-i);
}
void cap(Mill& m,V top,Ink yarn){
    V base=top+Z*.04;
    m.egg(base,{.121,.116,.092},yarn,21,10);
    auto roll=[&](double a,double offset){
        return base+V{.126*std::cos(a),.121*std::sin(a),-.023+.017*std::cos(a)+offset};
    };
    for(int i=0;i<48;++i){
        double a=i*2.*pi/48.;
        m.line({roll(a,.0),roll(a+.04,.027),roll(a+.065,.052)},.009,
               tone(yarn,.91+.22*noise(i)),5);
    }
    m.ring(base+Z*.01,{-.142,0,1},.112,.018,yarn,24);
    m.tube(base+V{0,-.127,.014},base+V{.001,-.14,.015},.021,bronze,10);
}
void swept(Mill& m,Look look){
    const bool isVoss=look.role==Role::Voss;
    V centre{.025,0,.039};
    m.egg(centre,{.102,.103,.103},look.hair,19,12);
    if(look.role==Role::Technician){
        m.egg({.097,0,-.024},{.063,.085,.129},look.hair,16,12);
        m.egg({.154,-.004,.061},{.071,.081,.064},look.hair,17,11);
        for(int k=0;k<7;++k)m.ring({.143+.004*k,0,.059},X,.065-.002*k,.005,
                                   k==2?berry:tone(look.hair,.91+.12*noise(k)),16);
    }
    int count=m.detail>1?37:18;
    for(int i=0;i<count;++i){
        double u=double(i)/count,a=-1.79+3.58*u;
        double x=-std::cos(a),y=std::sin(a);
        double crown=isVoss?.076:.066;
        V start{.105*x,.099*y,crown+.011*std::sin(7.*a)-.087*std::pow(std::abs(y),6.)};
        if(isVoss)start.z+=.012;
        V end{.116,.049*y,isVoss?.09:.026};
        V apex{.011+.074*x,.124*y+.047,(isVoss?.286:.223)-.094*y*y};
        m.bend(start,apex,end,(isVoss?.013:.011)+noise(i+19)*.006,tone(look.hair,.76+.42*noise(i+55)),7);
        if(i%4==0)m.bend(start-X*.01,apex+Z*.054,end+Z*.024,.002,tone(look.hair,1.19),7);
    }
    if(look.role==Role::Technician){
        for(int i:{-1,1})for(int k=0;k<3;++k){
            double y=i*(.079+.003*k);
            m.bend({-.053,y,.083},{-.087,y*1.33,-.008},{-.033,y*.89,-.115+.014*k},
                   .003+k*.001,look.hair,9);
        }
    }
}
void spectacles(Mill& m,Ink c){
    for(int k:{-1,1}){
        V b{-.114,.046*k,.017};
        m.ring(b,X,.04,.0034,c,25);
        m.tube(b,b+X*.002,.038,clear,21);
        m.line({b+Y*(k*.04),{-.062,k*.105,.016},{.034,k*.104,.026},{.061,.095*k,-.006}},.003,c,6);
    }
    m.bend({-.114,-.012,.021},{-.129,0,.039},{-.114,.012,.021},.003,c);
}
void profile(Mill& m,Look look){
    const bool petite=look.role==Role::Technician;
    // Radii and centre displacement at the jaw, cheek, temples and crown.
    const std::array<V,11> silhouette{{
        {.028,.018,-.056},{.073,.06,-.026},{.090,.071,-.009},
        {.102,.081,.002},{.109,.089,.006},{.112,.092,.009},{.112,.094,.009},
        {.111,.095,.009},{.104,.092,.012},{.076,.064,.017},{.015,.013,.012}
    }};
    auto face=[&](double u,double v){
        V r=sample(silhouette,v);double a=2*pi*(u-.5);
        double z=-.134+v*.265;
        double y=std::sin(a)*r.y;
        double cheek=std::exp(-std::pow((std::abs(y)-.059)/.029,2)-std::pow((z+.028)/.034,2));
        double dimple=std::exp(-std::pow((std::abs(y)-.041)/.027,2)-std::pow((z-.009)/.014,2));
        double x=std::cos(a)*r.x+r.z;
        if(x<0)x+=.009*dimple-.008*cheek;
        if(petite)y*=.963;
        return V{x,y,z};
    };
    m.cloth(m.detail==2?40:24,m.detail==2?29:16,.66,.28,look.skin,face,true);
    Ink pink=tone(look.skin,.88);
    m.egg({-.083,0,-.103},{.023,.039,.022},look.skin);
    m.egg({-.101,0,-.057},{.014,.035,.022},look.skin);
    m.bend({-.098,0,.034},{-.111,0,-.01},{-.125,0,-.025},petite?.011:.014,look.skin);
    m.egg({-.125,0,-.031},{.018,.016,.013},look.skin);
    for(double s:{-1.,1.}){
        m.egg({-.116,s*.011,-.036},{.014,.012,.008},pink);
        m.egg({-.122,s*.01,-.04},{.006,.005,.003},tone(look.skin,.48),9,5);
        m.egg({.019,s*.094,-.016},{.025,.013,.038},pink,14,9);
        m.egg({.013,s*.105,-.014},{.014,.004,.024},tone(pink,.89),10,7);
        m.bend({.008,s*.108,-.017},{.03,s*.11,.021},{.011,s*.106,.006},.003,look.skin,6);
        if(petite)m.orb({.011,s*.106,-.049},.006,brass);
        double pose=mariner(look)?.012:look.role==Role::Voss?-.008:.005;
        V centre{-.092,s*.042,.008};
        m.bend(centre+V{-.013,-s*.025,.026+pose},centre+V{-.004,s*.002,.037},
               centre+V{.015,s*.032,.025},mariner(look)?.006:.0046,tone(look.hair,.74),8);
        m.bend(centre+V{-.01,-s*.013,-.012},centre+V{.002,.012*s,-.023},
               centre+V{.016,.026*s,-.009},.0021,pink,6);
        if(mariner(look))for(int i=0;i<3;++i){
            m.bend(centre+V{.013,.02*s,.002},centre+V{.021,.034*s,.006-.008*i},
                   centre+V{.044,.04*s,.006-.012*i},.0014,pink,5);
        }
    }
    if(mariner(look)){
        makeBeard(m,look.hair);cap(m,{.007,0,.034},look.trim);
    }else swept(m,look);
    if(look.role==Role::Voss)spectacles(m,steel);
}
}
void makeBeard(Mill& m,Ink hair){
    for(int k:{-1,1}){
        m.bend({-.119,0,-.046},{-.12,.032*k,-.046},{-.084,.054*k,-.077},.012,hair);
        m.bend({-.021,.079*k,.014},{-.045,.101*k,-.071},{-.081,.048*k,-.107},.023,tone(hair,.96));
    }
    m.egg({-.062,0,-.112},{.061,.072,.052},tone(hair,.87),18,9);
    int n=m.detail==2?61:22;
    for(int i=0;i<n;++i){
        double a=pi*(double(i)/(n-1)-.5);
        double d=std::sin(a),f=std::cos(a);
        V p{-.043-.061*f,d*.08,-.042-.053*f};
        m.bend(p+Z*(.016*noise(i+2)),p-X*.027-Z*.022,p+V{-.013,d*.008,-.039-.037*noise(i+12)},
               .004+.005*noise(i+1),tone(hair,.81+.43*noise(i)),6);
    }
}
void cutaway(Mill& m,Look look){
    profile(m,look);
    V chin{-.116,0,-.064};
    m.egg(chin,{.004,.035,.011},Ink{0x441c21,Finish::Skin},14,6);
    Ink lip=mariner(look)?Ink{0x965d49,Finish::Skin}:Ink{0x9f5246,Finish::Skin};
    for(int i:{-1,1}){
        m.bend(chin+V{-.003,0,.008},chin+V{-.003,.011*i,.016},
               chin+V{.005,.034*i,mariner(look)?.008:.0},.0031,lip,8);
    }
}
void weathercoat(Mill& m,const Look& q){
    bool longCoat=q.role==Role::Voss,smock=q.role==Role::Technician;
    double hem=longCoat?.547:smock?.755:.759;
    std::array<V,8> profile{{
        {.158,.216,.004},{.159,.21,.012},{.145,.179,.008},{.143,.187,.011},
        {.154,.212,.002},{.152,.238,0},{.117,.251,.005},{.074,.106,.005}}};
    auto fold=[&](double u,double v){
        V r=sample(profile,v);double t=2*pi*u;
        double run=.007*std::sin(10*t+v*2.3)+.004*std::sin(21*t+v*3.);
        double wrinkle=.007*std::sin(57.*v+1.4*std::sin(3*t))*(1.-ramp(v,.25,.81));
        return V{r.z+(r.x+run+wrinkle)*std::cos(t),(r.y+run+wrinkle)*std::sin(t),
                 blend(hem,1.495,v)+.016*std::cos(5.*t)*(1.-v)};
    };
    m.cloth(m.detail==2?43:21,m.detail==2?26:13,1.17,1.,q.coat,fold,true);
    m.tube({.012,0,1.425},{0,0,1.558},.073,q.skin,13);
    // Raised seam and double stitched rain flap trace the cloth surface.
    for(double u:{.488,.492,.515,.519,.235,.765}){
        std::vector<V> points;
        for(int k=0;k<24;++k)points.push_back(fold(u,double(k)/23.)*1.003);
        m.line(points,.0028,tone(q.coat,.69),5);
    }
    std::vector<V> seam;
    for(int i=0;i<=30;++i)seam.push_back(fold(double(i)/30.,.02));
    m.line(seam,.005,tone(q.coat,.79),6);
    for(int k=1;k<=5;++k){
        V snap=fold(.513,k*.146)-X*.006;
        m.tube(snap,snap-X*.008,.009,longCoat?black:bronze,10);
    }
    for(int k:{-1,1}){
        V top{-.132,k*.124,1.28};
        m.plate(top,{.048,.099,.094},tone(q.coat,.91),.009);
        m.plate(top+V{-.017,.0,.041},{.033,.11,.031},tone(q.coat,1.036),.007);
        m.orb(top+V{-.034,0,.04},.006,brass,8);
        V lapel{-.098,k*.091,1.485};
        m.tri(lapel+V{-.04,.042*k,-.079},lapel+V{-.067,-.064*k,-.141},
              lapel+V{-.006,-.062*k,.017},q.trim);
    }
    if(!longCoat&&!smock){
        m.egg({.112,0,1.406},{.095,.22,.117},tone(q.coat,.871));
        m.ring({.018,0,1.447},Z,.131,.043,q.coat,22);
        if(mariner(q)){
            m.ring({.009,0,1.459},Z,.097,.035,navy,21);
            m.bend({-.121,.081,1.45},{-.262,.113,1.246},{-.135,.105,1.056},.012,black);
            m.orb({-.136,.11,1.065},.026,bronze);
        }
    }else{
        V id{-.168,.12,1.249};
        m.plate(id,{.01,.108,.076},sheet,.002);
        m.plate(id+V{-.006,-.031,0},{.005,.028,.061},longCoat?red:jade);
        m.text(longCoat?"VOSS":"ENG",id+V{-.007,.018,0},.015,black);
        m.tube(id+Z*.029,id+Z*.072,.01,iron,8);
    }
}
void microphone(Mill& m,V p){
    V end=p+V{-.023,0,.134};
    m.tube(p-Z*.122,end,.021,black);
    m.tube(end,end+Z*.038,.031,iron);
    m.egg(end+Z*.065,{.059,.061,.073},{0x101723,Finish::Cloth},15,10);
    m.plate(end-Z*.015,{.085,.1,.065},teal,.011);
    m.text("LIVE",end+V{-.044,0,-.011},.021,cream);
}
void signal(Mill& m,V base,double height,bool lens){
    m.tube(base-Z*height*.33,base+Z*height*.61,.024,black,9);
    m.cone(base+Z*height*.59,base+Z*height*.77,.025,.05,brass,10);
    m.tube(base+Z*height*.76,base+Z*height*.81,.05,lens?white:steel,11);
}
}
