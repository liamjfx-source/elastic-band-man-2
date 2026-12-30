#include "BTECove.h"
#include "BTECast.h"
namespace bte::art::cove {
namespace {
void plan(Mill& m,V root){
    auto page=m.offset(root,spin(Z,.094));
    page.plate({},{.371,.558,.013},tone(walnut,.714),.004);
    page.plate(Z*.013,{.363,.54,.018},sheet,.004);
    V ink=Z*.024;
    auto stroke=[&](V a,V b){page.tube(a+ink,b+ink,.002,teal,6);};
    V vert{.091,0,0},wide{0,.267,0},skew{.054,.049,0};
    for(double k:{-1.,1.}){
        V p=V{-.041,.115*k,0};
        stroke(p,p+vert);stroke(p,p+skew);
        stroke(p+skew,p+skew+vert);stroke(p+vert,p+skew+vert);
    }
    V corner{-.041,-.115,0};wide.y=.23;
    for(V d:{V{},vert,skew,skew+vert,vert*.749})stroke(corner+d,corner+wide+d);
    page.type("FIRST CHEST",ink-X*.119,Y,X,.026,teal);
    page.type("3",ink+V{.071,-.188,0},Y,X,.048,red);
    for(int j=0;j<9;++j){
        V p{-.145+j*.036,.233,.026};
        page.tube(p,p+Y*(j%3?.011:.019),.0014,bronze,5);
    }
    for(double k:{-1.,1.})page.tube({.12,.068*k,.027},{.144,.068*k,.027},.006,brass);
}
void toolboxOpen(Mill& m,V root){
    auto a=m.offset(root);
    a.plate(Z*.011,{.289,.495,.022},red,.006);
    for(double k:{-1.,1.}){
        a.plate({.129*k,0,.092},{.019,.472,.176},red,.008);
        a.plate({0,.238*k,.092},{.272,.021,.176},red,.006);
        a.plate({-.144,.145*k,.14},{.022,.054,.061},brass,.008);
        a.plate({.141,.169*k,.167},{.037,.071,.056},iron);
    }
    for(int i=0;i<4;++i){
        V pt{.054*i-.071,-.142,.119};
        a.tube(pt,pt+Y*.31,.008,steel,7);
        a.tube(pt-Y*.041,pt+Y*.072,.021,i%2?teal:hazard,9);
    }
    auto lid=m.newPart("Toolbox hinges",[root](const Cue& c){
        return about(root+V{.141,0,.174},Y,c.p().home.tools?1.811:0.);
    });
    lid.plate(root+Z*.201,{.289,.489,.047},red,.018);
    lid.line({root+V{0,-.093,.219},root+V{0,-.093,.28},root+V{0,.093,.28},root+V{0,.093,.219}},.016,dark);
    for(double k:{-1.,1.})lid.plate(root+V{-.149,.141*k,.189},{.02,.043,.049},bronze);
}
void dovetail(Mill& a,Ink timber){
    for(int j=0;j<5;++j){
        double z=.084+j*.099;
        auto cut=tone(timber,.83+.23*noise(j+11));
        for(int k:{-1,1}){
            a.plate({.485*k,0,z},{.065,j%2?.579:.707,.098},cut,.004);
            a.plate({0,.321*k,z},{j%2?1.042:.912,.064,.098},tone(cut,.96),.004);
            for(double s:{-1.,1.})a.bolt({.438*k,.354*s,z},Y*s,.006,bronze);
        }
    }
    for(double k:{-1.,1.}){
        V end{.518*k,0,.336};
        a.plate(end,{.019,.236,.113},bronze,.012);
        a.line({end-Y*.082,end-Y*.082+V{.038*k,0,-.056},
            end+Y*.082+V{.038*k,0,-.056},end+Y*.082},.014,dark);
        V clasp{.302*k,-.362,.49};
        a.plate(clasp,{.098,.032,.172},brass,.008);
        a.plate(clasp+V{0,-.021,0},{.04,.021,.08},bronze,.006);
        a.bolt(clasp+V{0,-.039,.016},-Y);
    }
    a.plate({0,0,.031},{1.035,.709,.061},walnut,.006);
}
}
void crate(Mill& m,V p,double turn,Ink timber,bool ghost){
    auto box=m.offset(p,spin(Z,turn));
    if(ghost){
        for(double k:{-1.,1.})for(double i:{-1.,1.}){
            V pt{.52*k,.354*i,.046};
            box.tube(pt,pt+Z*.596,.012,timber,6);
            box.tube(pt,pt-X*.207*k,.013,timber,6);
            box.tube(pt,pt-Y*.204*i,.013,timber,6);
            box.tube(pt+Z*.591,pt+Z*.591-X*.461*k,.016,timber,6);
        }
        box.plate(Z*.349,{1.021,.687,.536},clear);
        box.type("CHEST",{0,0,.62},Y,X,.132,timber);
        return;
    }
    dovetail(box,timber);
    for(int i=0;i<5;++i)box.plate({0,.141*(i-2),.575},{1.053,.139,.091},tone(pine,.83+.179*noise(i+83)),.007);
    box.plate(Z*.532,{1.061,.711,.025},bronze);
    for(double k:{-1.,1.})box.plate({.419*k,0,.621},{.069,.698,.022},walnut,.005);
}
// A cantilever leaves the seaward side open. No front posts can
// materialize under the player, inside the chest or across the footpath.
void woodshop(Mill& m){
    auto roof=m.newPart("Arthur's roof timbers",[](const Cue& c){
        return hide(!c.p().home.roofed);
    });
    auto sketch=m.newPart("Carpenter's chalk line",[](const Cue& c){
        return hide(!c.play.awningPreview);
    },false);
    const V peak{16.683,3.78,2.861},lip{14.86,3.78,2.441};
    for(double y:{-1.405,1.405}){
        V a=lip+Y*y,b=peak+Y*y;
        sketch.bar(a,b,.033,.034,mint);
        roof.bar(a-Z*.065,b-Z*.065,.101,.112,walnut,.007);
        roof.bolt(a-Z*.065-X*.041,-X,.021,brass);
    }
    for(V p:{peak,lip}){
        sketch.tube(p-Y*1.403,p+Y*1.403,.017,mint,8);
        roof.plate(p-Z*.082,{.068,2.928,.163},tone(oak,.853),.006);
    }
    for(int side:{-1,1}){
        V foot=canopyPost(side);
        sketch.tube(foot,foot+Z*2.69,.015,mint,8);
        sketch.ring(foot+Z*.015,Z,.119,.013,cream,13);
        roof.plate(foot+Z*1.318,{.115,.115,2.636},walnut,.008);
        roof.plate(foot+Z*.142,{.146,.146,.284},iron,.008);
        roof.bar(foot+Z*1.822,foot-X*.91+Z*2.39,.096,.124,oak,.008);
        roof.bar(foot+Z*2.013,foot+X*.437+Z*2.682,.088,.11,walnut,.007);
        roof.bolt(foot+Z*.164-X*.074,-X,.017,zinc);
        for(double z:{1.872,2.08,2.52})roof.bolt(foot+Z*z+Y*(.06*side),Y*side,.017,brass);
    }
    for(int k=-2;k<=2;++k){
        V mid=Y*(.58*k);
        roof.bar(lip+mid-Z*.05,peak+mid-Z*.05,.075,.092,oak,.008);
    }
    for(int n=0;n<15;++n){
        V a=Y*((n-7)*.1932)+Z*.026;
        roof.bar(lip+a,peak+a,.191,.046,tone(pine,.74+noise(n+22)*.23),.004);
    }
    auto tin=roof.offset(lip+Z*.073,spin(Y,-std::atan2(.42,1.823)));
    tin.plate({.94,0,0},{1.94,2.96,.018},teal,.004);
    for(int i=-7;i<=7;++i)tin.tube({-.03,i*.2,.006},{1.909,i*.2,.006},.016,bronze,7);
    for(double k:{-1.,1.})tin.plate({.94,k*1.473,0},{1.946,.041,.079},bronze,.006);
    for(int j=0;j<3;++j){
        V p{16.11,3.78,1.412+j*.238};
        roof.plate(p,{.052,2.359,.186},tone(oak,.789+noise(j+27)*.15),.009);
        for(double y:{-.978,.978})roof.bolt(p+Y*y-X*.033,-X,.012,bronze);
        for(int i=-2;i<=2;++i){
            V q=p-X*.034+Y*(.39*i);
            if(!j)roof.tube(q,q-X*.067+Z*.024,.012,iron,9);
            if(j==0&&i>0)roof.ring(q-X*.041-Z*.046,X,.062,.017,twine,16);
        }
    }
    roof.text("DRY STORE",{16.072,3.78,1.88},.136,cream);
    roof.plate({16.002,3.78,2.021},{.284,2.316,.057},pine,.005);
    for(int i=0;i<5;++i){
        V p{15.986,3.78+.321*(i-2),2.052};
        roof.tube(p,p+Z*.171,.088,i%2?teal:petrol,15);
        roof.tube(p+Z*.171,p+Z*.194,.091,zinc,15);
        roof.plate(p+V{-.086,0,.089},{.012,.092,.061},sheet);
    }
    V bar{16.123,3.78,2.412};
    roof.plate(bar,{.139,2.468,.109},walnut,.008);
    for(int i=-4;i<=4;++i){
        double y=i*.282;
        V p=bar+Y*y-Z*(.119-.004*i*i);
        roof.tube(bar+Y*y,p,.006,black,6);
        roof.tube(p,p-Z*.04,.021,brass,9);
        roof.egg(p-Z*.071,{.037,.037,.046},warm,8,6);
    }
}
void craftTable(Mill& m){
    V p=benchHome-Z*.019;
    for(int k:{-1,1})for(int j:{-1,1}){
        V foot{15.86+k*.299,3.78+j*.968,0};
        m.plate(foot+Z*.421,{.108,.116,.842},walnut,.011);
        m.bar(foot+Z*.227,foot+V{0,-.483*j,.83},.072,.057,oak,.005);
        m.bolt(foot+V{-.06,0,.661},-X,.021,dark);
    }
    m.plate({15.861,3.78,.786},{.748,2.153,.164},walnut,.016);
    m.plate({15.861,3.78,.233},{.621,2.156,.064},walnut,.008);
    for(int j=0;j<5;++j){
        V pt{15.86+.171*(j-2),3.78,.909};
        m.plate(pt,{.17,2.228,.104},tone(oak,.832+.331*noise(471+j)),.006);
        for(double k:{-1.,1.})m.bolt(pt+V{0,.947*k,.053},Z,.008,iron);
    }
    for(int i=0;i<4;++i)m.plate({15.89,3.689,.307+.071*i},{.404,1.036,.064},pine,.004);
    label(m,{15.476,3.79,.766},"MAKE",.083,cream);
    toolboxOpen(m,p+V{.211,-.77,0});
    plan(m,p+V{.137,.021,.016});
    lantern(m,p+V{.128,.849,0},1.07,false);
    teacup(m,p+V{.525,.717,0});
    auto mallet=m.newPart("Chest mallet",[p](const Cue& c){
        double q=c.play.pose.reach;
        return about(p+V{.191,.431,0},Y,c.p().home.packed?-1.12*std::sin(q*15.)*q:0.);
    });
    hammer(mallet,p+V{.045,.433,.033});
    loopSpool(m,p+V{.611,.411,0},.061,.123,twine);
    for(int i=0;i<27;++i){
        V pt=p+V{.016+noise(973+i)*.794,noise(83+i)*2.072-1.036,.011};
        if(std::abs(pt.y-p.y)<.33&&pt.x<p.x+.384)continue;
        m.ring(pt,Y.spun(i*.572),.013+noise(i+65)*.017,.003,pine,8,-.27,4.);
    }
    auto selected=m.newPart("Plan checked",[](const Cue& c){return hide(!c.p().home.plan);});
    selected.ring(p+V{.161,.039,.048},Z,.187,.006,mint,17);
    auto sample=m.newPart("Hand-built scale sample",[](const Cue& c){return hide(!c.p().home.plan);});
    auto kit=sample.offset(p+V{.584,-.027,0},spin(Z,pi*.42),.444);
    crate(kit,{},0.,pine,false);
}
}
namespace bte::art {
void shore(Mill& m,Room){
    cloudDeck(m,{},true);
    dock::river(m,{-8.25,0,islandMoor.z+keelWater},735.,669.,cove::ocean,true);
    coast(m,true);
    cove::shack(m);cove::craftTable(m);cove::firepit(m);cove::woodshop(m);
    cove::newTitle(m);cove::plots(m);cove::islandClutter(m);
    boat(m,islandMoor,false);
    // Arthur has gone ahead of the player and points to the island sign.
    cast::perform(m,cast::helm,{{11.839,-1.779,0},spin(Z,-.228)},[](const Cue& c){
        cast::Manner s;
        double point=c.p().home.owned?.0:1.-ramp(c.t,6.9,11.7);
        s.wrist[1]=blend(V{-.283,.312,.77},{-.069,.712,1.268},point);
        s.turn=-.344*point;s.nod=.067*std::sin(2.17*c.t);s.blink=std::sin(c.t*1.49)>.994;
        return s;
    });
}
void islandEffects(Mill& m,const World& w){
    auto& s=w.state();const auto& h=s.p.home;
    double age=w.options.lowerMotion?.41:s.clock.elapsed;
    if(s.room()==Room::Crossing){
        // Ripples originate alongside the moving hull and spread astern.
        double travel=s.clock.travel;
        V root=boatAt(travel)-Z*.387;
        auto foam=m.offset(root,spin(Z,boatYaw(travel)));
        for(double k:{-1.,1.})for(int i=0;i<5;++i){
            double q=std::fmod(.819*age+i*.2,1.);
            V p=V{1.896-3.736*q,k*(.944+.204*q),0};
            foam.bend(p,p+V{-.363,k*.433,.059},p+V{-1.269,k*.523,0},.008+.022*peak(q,1.),
                   {0x91b1b7,Finish::Foam},4);
        }
        if(s.clock.travel>.174&&s.clock.travel<.913){
            double flow=ramp(s.clock.travel,.174,.286)*(1.-ramp(s.clock.travel,.798,.913));
            for(int n=0;n<(m.detail==2?141:54);++n){
                double age1=std::fmod(age*1.59+noise(n*353+13),1.);
                double x=1.533-age1*(1.721+noise(n*245+578)*2.76);
                double y=.791+age1*(noise(n+815)*.934+.486);
                double z=age1*(1.-age1)*flow*(1.216+noise(n*3737+731));
                double radius=flow*(.011+noise(n+742)*.044)*std::sin(pi*age1);
                if(radius<.0002)continue;
                V at{x,(n%2?-1.:1.)*y,z-.057};
                foam.tri(at-X*(radius*1.71),at+X*radius,at+Z*radius,{0xd4edee,Finish::Foam});
            }
        }
        return;
    }
    if(h.chest){
        cove::crate(m,h.at,h.angle,oak,false);
        auto box=m.offset(h.at,spin(Z,h.angle));
        box.plate({0,-.36,.33},{.392,.015,.159},teal);
        box.type("WOOD "+std::to_string(h.stash),{0,-.371,.33},X,Z,.058,cream);
        if(h.stash)box.ring({0,-.383,.38},Y,.012,.004,mint,10);
    }
    if(s.hand.mode==Work::Placing){
        bool ready=w.canPlace();Ink colour=ready?mint:ember;
        cove::crate(m,w.candidate(),s.angle,colour,true);
        double x=h.expanded?30.66:23.1,lo=h.expanded?-7.14:-5.12,hi=h.expanded?9.:5.71;
        m.line({{12.02,lo,.054},{x,lo,.054},{x,hi,.054},{12.02,hi,.054}},.013,lemon,5,true);
    }
    if(h.fire)for(int i=0;i<13;++i){
        double q=std::fmod(.83*age+noise(423+i),1.);
        V p=V{19.18,2.98,.206}+aim(i*.77)*(.12*(1.-q));
        m.cone(p,p+Z*(.334+.334*peak(q,1.))+X*(.161*q),.084,.006,i%2?warm:ember,6);
    }
}
}
