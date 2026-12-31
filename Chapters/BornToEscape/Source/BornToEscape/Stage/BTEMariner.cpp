#include "BTECove.h"
#include "BTECast.h"
namespace bte::art::cove {
void lantern(Mill& m,V root,double scale,bool lit,bool supplied){
    auto a=m.offset(root,{},scale);
    a.lathe({},Z*.142,{{0,.107},{.081,.124},{.451,.119},{.7,.089},{.81,.081},{1,.078},{1,0}},iron,17);
    a.tube(Z*.142,Z*.16,.076,brass,17);
    for(double k:{-1.,1.})a.line({{0,.093*k,.064},{0,.144*k,.142},{0,.143*k,.32},
        {0,.071*k,.411},{0,.053*k,.444}},.013,iron,9);
    a.egg(Z*.253,{.1,.089,.134},clear,17,10);
    for(int i:{-1,1})for(int j:{-1,1})a.tube({i*.048,j*.068,.125},{i*.091,-j*.083,.376},.004,bronze,6);
    a.lathe(Z*.357,Z*.459,{{0,.124},{.369,.119},{.431,.091},{.71,.079},{.799,.098},{.9,.092},{1,.051}},
        bronze,19);
    a.ring(Z*.414,X,.151,.006,iron,22,-.71,pi+.71);
    a.tube(Z*.163,Z*.191,.028,dark,10);
    auto lamp=lit?a:a.newPart("Penny lantern",[](const Cue& c){return hide(!c.p().home.lantern);},false);
    lamp.egg(Z*.213,{.041,.041,.073},warm,11,9);
    if(supplied)lamp.light({-.041,0,.218},0xffbd60,47.,1.92);
}
void seat(Mill& m,V p){
    for(int j=0;j<4;++j)
        m.plate(p+V{(j-1.5)*.134,0,0},{.131,1.843,.061},tone(oak,.78+noise(j)*.394),.012);
    for(double k:{-1.,1.}){
        m.plate(p+V{0,k*.616,-.201},{.378,.073,.4},walnut,.024);
        for(double x:{-.195,.207})m.bolt(p+V{x,.756*k,.032},Z,.011,brass);
    }
}
namespace {
constexpr Ink greenHull{0x296e67,Finish::Lacquer};
double beam(double t){
    return (.035+1.08*std::pow(std::max(0.,1.-std::pow(std::abs(2.*t-1.),2.63)),.67))*(1.08-.17*t);
}
V sheer(double u,double v,double side){
    double x=2.*u-1.;
    return {x*(2.836+.48*v),side*(.055+beam(u)*std::sqrt(.013+v*1.05)),
        -.611+v*1.594+std::pow(std::abs(x),2.1)*(.083+.263*v)+.084*x};
}
void ribs(Mill& m){
    for(double k:{-1.,1.}){
        for(int j=0;j<11;++j){
            auto panel=[=](double u,double v){return sheer(k>0?1.-u:u,(v+j)/11.,k);};
            m.cloth(37,3,6.541,.156,tone(j<4?walnut:j<9?greenHull:j==9?cream:oak,.891+.19*noise(j+93)),panel);
            std::vector<V> seam;
            for(int i=0;i<=35;++i){
                V q=sheer(i/35.,(j+.99)/11.,k);seam.push_back(q);
                if(i%3==1&&j>5)m.bolt(q+V{0,.009*k,-.033},Y*k,.0095,bronze);
            }
            m.line(seam,j==10?.058:.011,j==10?pine:j==8?walnut:tone(greenHull,.71),7);
        }
        for(int i=1;i<16;++i){
            double v=i/16.;
            std::vector<V> rib;
            for(int j=0;j<=8;++j)rib.push_back(sheer(v,j/8.,k)-Y*k*.031);
            m.line(rib,.039,walnut,7);
            if(i%4==0){
                V cleat=rib.back();
                m.tube(cleat,cleat+Z*.084,.022,bronze);
                m.tube(cleat+Z*.075-X*.099,cleat+Z*.075+X*.099,.021,steel);
            }
        }
        for(double u:{0.,1.}){
            V end=sheer(u,1.,k);
            m.bar(sheer(u,0.,k),end+Z*.12,.146,.115,walnut,.016);
            m.bar({end.x*.814,0,.031},end,.107,.104,bronze,.014);
        }
    }
    for(int j=-5;j<=5;++j){
        double half=2.836-.04*j*j;
        m.plate({-.083,.169*j,.126},{2.*half,.165,.077},tone(walnut,.69+.36*noise(41+j)),.011);
    }
    seat(m,{-.213,0,.628});seat(m,{1.128,0,.566});
    m.plate({-2.312,0,.474},{.722,1.016,.579},teal,.046);
    m.plate({-2.299,0,.788},{.794,1.087,.092},walnut,.016);
    m.tube({-2.386,.84,.391},{-2.386,.84,2.711},.043,walnut,12);
    m.tube({-2.398,.86,2.61},{-2.393,.283,2.61},.024,bronze);
    m.line({{-2.391,.837,1.8},{-2.391,.592,2.607},{-2.391,.31,2.607}},.011,twine,6);
    lantern(m,{-2.392,.308,2.107},.89,true);
    // Open helm, wheel aligned to Arthur's two moving wrists.
    m.plate({-1.038,0,.684},{.342,.731,.982},walnut,.067);
    m.plate({-1.038,0,1.185},{.392,.763,.058},oak,.021);
    m.tube({-.964,0,1.137},{-1.293,0,1.38},.053,bronze);
    wheel(m,{-1.261,0,1.352},V{-.93,0,.381}.unit(),.222,walnut);
    gauge(m,{-1.235,.221,1.134},.104,.746);
}
void provisions(Mill& m){
    for(int i=0;i<9;++i){
        V pt{1.58+.13*(i%3),-.34+.268*(i/3),.302+.244*(i%3)};
        m.orb(pt,.152,i%3==0?teal:i%3==1?red:peel,11);
        for(double j:{-.083,.083})m.ring(pt+Z*j,Z,.132,.008,rope,15);
    }
    for(int j=0;j<4;++j)m.ring({1.115,.136,.614+.022*j},Z,.198,.016,twine,15);
    for(double sign:{-1.,1.}){
        V centre{1.054,sign*1.102,.629};
        m.egg(centre,{.153,.152,.214},tone(oak,.71),13,9);
        for(int j=0;j<6;++j)m.ring(centre,Z.spun(.1)+aim(j*pi/6.),.159,.007,twine,14);
        m.line({centre+Z*.13,{1.061,sign*.993,1.102},{1.03,sign*.679,.81}},.014,rope);
        V shaft{.037,.885*sign,.892};
        m.tube(shaft-X*1.973,shaft+X*1.318,.023,pine);
        m.plate(shaft+X*1.616,{.614,.103,.033},oak,.015);
    }
    for(int i=0;i<=9;++i){
        for(double k:{-1.,1.}){
            V p{1.584,i*.113-.516,.193};
            V high=V{2.212,-.419+k*i*.081,.82};
            m.bend(p,{1.655,p.y,.986},high,.006,rope,6);
        }
    }
    lantern(m,{-2.33,-.227,.836},.791,true);
}
}
}
namespace bte::art {
void boat(Mill& m,V anchor,bool moving){
    auto craft=m.newPart("Arthur's clinker boat",[anchor,moving](const Cue& c){
        if(moving)return Transform{anchor+boatAt(c.play.clock.travel),spin(Z,boatYaw(c.play.clock.travel))};
        double swing=c.calm?0.:.033*std::sin(1.852*c.t)*ramp(c.t,0.,.71);
        return Transform{anchor+Z*swing,spin(X,.294*swing)};
    });
    cove::ribs(craft);cove::provisions(craft);
    if(moving){
        cast::navigator(m,{{-1.65,0,.171},spin(Z,pi)});
        auto wash=m.newPart("Breaking wake",[](const Cue& c){
            double q=c.play.clock.travel;
            double flow=underway(q);
            double open=ramp(flow,0.,.094)*(1.-ramp(flow,.918,1.));
            V keel=boatAt(q).flat()+Z*keelWater;
            // Do not pull the foam through the hull while accelerating.
            return Transform{keel,spin(Z,boatYaw(q)),open<.055?0.:1.};
        },false);
        for(int j=0;j<51;++j)for(double k:{-1.,1.}){
            double x=-1.48-j*.174,y=1.46+.041*j+.313*noise(j+15);
            V p{x,k*y,.067+.057*noise(j)};
            for(int n=0;n<2;++n){
                V drift{-.31-.312*noise(n+8*j),k*(.311+.566*noise(n+9*j)),.003};
                V start=p+Y*(k*(noise(j*57+n)*.19-.14));
                V edge=start+drift+V{-.63,.16*k,0.};
                wash.tri(start,start+drift+V{-.061,.031*k,.074},edge,
                    tone({0xb3dfda,Finish::Foam},.68+.283*noise(j+9)));
                wash.tri(start,start+drift+V{.107,.19*k,-.015},start+drift+V{-.061,.031*k,.074},
                    tone({0xe5f1df,Finish::Foam},.76+.16*noise(j)));
            }
        }
    }
}
void crossing(Mill& m){
    using namespace dock;
    cloudDeck(m,{71.,0,-3.},true);
    river(m,{77.,0,keelWater},796.,617.,cove::ocean,true);
    // Centre the same bridge and stair in the reverse angle. Keep its animated
    // crowd, but do not remount the TV or duplicate Arthur on the road.
    SetPieces behind;
    Mill city(behind,"Last light",1);
    suspension(city,false);ladderQuay(city);parade(city,false);
    for(auto& part:behind)if(part.name=="Crowd"||part.name=="They close ranks"){
        part.animate=[action=std::move(part.animate)](const Cue& c){
            Play leaving=c.play;leaving.pos={24.21,1.6,0.};leaving.clock.crowd=1.;
            return action({leaving,{},c.t,c.calm,c.vocal});
        };
    }
    compress(behind);placeAll(m.parts,std::move(behind),-cityMoor);
    boat(m,{},true);
    // The pilot's approach shares the island mesh source and surveyed waterline.
    auto destination=m.offset(origin(Room::Island)-origin(Room::Crossing));
    coast(destination,false);
    cove::seaBirds(m,true);
    for(int i=-8;i<=8;++i){
        double x=-38.-noise(i+72)*29.;
        V height{13.,8.991,7.43+noise(i+933)*22.14};
        auto house=m.offset({x,i*9.81,-1.41});
        harbourBlock(house,237+i,height,false);
        if(!(i%3))smokestack(m,house.local.at+X*2.,height.z*1.61,i+22,false);
    }
    for(int i=0;i<8;++i){
        double x=43.678+i*11.43;
        V at{x,(i%2?1.:-1.)*(31.601+noise(i+73)*8.51),-1.737};
        cove::rocks(m,at,{7.36,5.96,2.11+noise(i+86)*4.811},277+i);
    }
}
}
