#include "BTEHarbour.h"

namespace bte::art::dock {
namespace {
uint32_t gradient(uint32_t lo,uint32_t hi,double t){
    auto part=[&](int n){return uint32_t(blend(double((lo>>n)&255),double((hi>>n)&255),clamp(t)))<<n;};
    return part(16)|part(8)|part(0);
}
void lighthouse(Mill& m,V at,double r){
    m.orb(at,r,white,10);
    m.egg(at,{r*2.3,r*2.3,r*.48},{0x91d1ff,Finish::Beam},9,5);
}
}
namespace {
// A repeatable field on a ray, continuous through the north seam. Flatten
// the high cloud deck into long shear bands and break up its sunward edge.
double cell(double x,double y,double z){
    auto ix=int(std::floor(x)),iy=int(std::floor(y)),iz=int(std::floor(z));
    double fx=ease(x-ix),fy=ease(y-iy),fz=ease(z-iz);
    auto corner=[&](int i,int j,int k){
        return noise(uint32_t(ix+i)*0x82da43afu+uint32_t(iy+j)*0xb1bbb39bu+uint32_t(iz+k)*0x5caa14ebu);
    };
    auto row=[&](int j,int k){return blend(corner(0,j,k),corner(1,j,k),fx);};
    auto plane=[&](int k){return blend(row(0,k),row(1,k),fy);};
    return blend(plane(0),plane(1),fz);
}
double bank(V d){
    double x=(d.x+.41*d.y)*3.18,y=(d.y-.41*d.x)*4.71,z=7.4*d.z;
    double out=0,n=.548;
    for(int i=0;i<5;++i){
        out+=n*cell(x,y,z);
        x=2.17*x+4.21;y=y*1.87-2.114;z=z*2.091+.383;n*=.47;
    }
    return out;
}
}
void sky(Mill& m,V centre,bool morning){
    // Dawn and a second luminance for the storm are paired at each vertex.
    // Move the horizon with the hull so the bright path stays under the sun.
    auto dome=m.newPart("Weather horizon",[centre](const Cue& c){
        return Transform{c.play.room()==Room::Crossing?boatAt(c.play.clock.travel):centre};
    },false);
    auto& mesh=dome.batch().sections[Finish::Firmament];
    int w=m.detail==2?371:199,h=m.detail==2?124:73;
    auto shell=[](double u,double v){
        double angle=v<.123?blend(-.79,.0,v/.123):1.569*std::pow((v-.123)/.877,1.62);
        return aim(2*pi*(1.-u),angle)*522.;
    };
    dome.cloth(w,h,1.,1.,{0xffffff,Finish::Firmament},shell,true);
    const V sunrise=aim(.544,.142);
    for(auto& v:mesh.vertices){
        V d=v.p.unit();
        double edge=clamp(d.z*1.79);
        double sun=clamp(d.dot(sunrise));
        double silver=std::pow(sun,19.),glare=std::pow(sun,198.);
        double layer=bank(d+Z*.063);
        double curl=bank(d.spun(-.63)+Z*.414);
        double storm=ramp(.79*layer+.21*curl,.286,.657);
        double cover=ramp(layer+.137*(curl-.39)-.239*silver,.377,.663)*ramp(d.z,.017,.168);
        uint32_t grad=gradient(gradient(0xe4ab89,0x83a9d5,ramp(d.z,.0,.287)),0x365782,edge);
        uint32_t stratus=gradient(0xf6c79c,0x625c6e,clamp((layer-.4)*2.7-.36*silver));
        uint32_t glow=gradient(0xf79555,0xffebaf,silver);
        v.rgb=gradient(gradient(grad,stratus,cover),glow,clamp(.776*silver+.813*glare));
        // Packed UV carries grey values, not a hidden sky texture.
        v.u=clamp(.016+.086*(1.-edge)+.132*(1.-storm)*ramp(d.z,-.04,.18));
        v.v=0.;
    }
    if(morning){
        auto light=m.newPart("Rising sun",[centre,sunrise](const Cue& c){
            auto sailing=c.play.room()==Room::Crossing;
            double k=sailing?firstLight(c.play.clock.travel):1.;
            V here=sailing?boatAt(c.play.clock.travel):centre;
            return Transform{here+sunrise*461.-Z*(81.*(1.-k)),{},ramp(k,.24,.878)};
        },false);
        light.orb({},7.31,{0xffdfa7,Finish::Bulb},24);
        for(double l:{10.9,13.6,17.8,26.7,39.3})
            light.orb({},l,{0xffcc85,Finish::Beam},14);
    }
}
void river(Mill& m,V p,double dx,double dy,Ink water,bool coast){
    auto a=m.newPart("Wind against tide",{},false).offset(p);
    auto wave=[&](double x,double y){
        return .036*std::sin(x*1.41+y*.62)+.067*std::cos(x*.273-y*.71)+.022*std::sin(y*3.58+x*.41);};
    // Spend vertices around the keel and the beach. Far vertices span
    // uninterrupted water to the horizon, beyond the lowest sky line.
    auto distribute=[&](double n,double length,double stretch){
        double z=2.*n-1.;
        if(!coast)return z*.5*length;
        return z*stretch+z*std::pow(std::abs(z),6)*(.86*length-stretch);
    };
    auto grid=[&](double u,double v){
        double x=distribute(u,dx,coast&&p.x>50.?123.:50.),y=distribute(v,dy,35.);
        return V{x,y,wave(x,y)};
    };
    int nx=coast?(m.detail==2?288:119):(m.detail==2?147:67);
    int ny=coast?(m.detail==2?153:74):(m.detail==2?147:67);
    a.cloth(nx,ny,dx,dy,water,grid);
    if(coast){
        auto& mesh=a.batch().sections[water.finish];
        for(auto& v:mesh.vertices){
            const V local=v.p-a.local.at;
            double x=local.x+p.x,y=local.y+p.y;
            double shoreX=x-(p.x>50.?coastOffset.x:0.);
            double shallow=ramp(shoreX,-63.,1.)*(1.-ramp(std::abs(y),14.,54.));
            double sheen=.5+.5*std::sin(.202*x-.326*y);
            auto colour=gradient(0x123344,0x257686,.368+.413*sheen+.076*std::cos(.083*x));
            v.rgb=gradient(colour,0x41b5b0,.91*shallow);
            v.u=x*.368+.038*std::sin(y*.5);v.v=y*.583;
        }
    }
    for(int k=0;k<(coast?1071:254);++k){
        double x=(noise(k+42)-.5)*(coast?235.:dx),y=(noise(k+374)-.5)*(coast?92.:dy);
        V pos{x,y,.057+wave(x,y)};
        V along{.056+noise(k+881)*.451,.116,.021};
        a.tri(pos-along,pos+along,pos+Y*(noise(k+305)*.087+.024),
              tone(coast?Ink{0xc1e0de,Finish::Foam}:milky,.484+.473*noise(k+935)));
    }
}
void vapour(Mill& m,V spout,double size,int seed){
    // Rolling puffs in three overlapping phases keep the skyline from popping.
    for(int i=0;i<3;++i){
        auto column=m.newPart("Condensation",[seed,spout,size,i](const Cue& c){
            double age=std::fmod((c.calm?0.:c.t*.33)+noise(seed)+i/3.,1.);
            double r=size*(.21+age*.91)*ramp(age,0.,.191)*(1.-ramp(age,.63,1.));
            return Transform{spout+V{1.98*age*age,.416*age,age*3.92}*size,spin(Z,.51*age),r};
        },false);
        for(int j=0;j<4;++j)column.egg({noise(i*7+j)-.5,noise(j+681)-.5,.273*j},
                      {.79,.74,.83},{0xb1ced6,Finish::Beam},m.detail==2?9:6,5);
    }
}
void squall(Mill& m,V centre,double w,double h,double depth,int density){
    // Mesh ribbons in four continuously falling tiers. Wind and slower rain
    // replace the motion under steady-signal mode. Endpoints wrap out of frame.
    for(int k=0;k<4;++k){
        auto rain=m.newPart("Rain",[k,depth](const Cue& c){
            double v=std::fmod((c.calm?.277:c.t)*(.84+k*.032)+.25*k,1.);
            return Transform{V{.143,.033,-1}*(depth*v)};
        },false);
        int count=m.detail>1?density:std::max(80,density/3);
        for(int j=0;j<count;++j){
            uint32_t i=uint32_t(k*155927+j*7+1500033);
            V top=centre+V{(noise(i)-.5)*w,(noise(i+1)-.5)*h,noise(i+2)*depth};
            double s=.063+.227*noise(i+3);
            V tail=top+V{.143,.033,-1}*s;
            V width=aim(i*1.537)*(.0022+.0037*noise(i+4));
            auto tint=tone(milky,.566+.33*noise(i+5));
            if(j%4==0)tint.finish=Finish::Beam;
            rain.tri(top-width,top+width,tail,tint);
        }
    }
}
void search(Mill& m,V p,V direction,double breadth,double throwLen){
    V d=direction.unit();
    auto head=m.offset(p,along(d));
    head.tube(-Z*.252,Z*.087,.21,iron,12);
    head.tube(Z*.067,Z*.112,.177,white,14);
    head.ring(Z*.111,Z,.19,.016,brass,16);
    head.cone(Z*.115,Z*throwLen,.166,breadth,{0xafd9ff,Finish::Beam},15);
    head.light(Z*.211,0xb1ddff,9155.,throwLen*1.22,Z,std::atan2(breadth,throwLen)/deg+1.31);
}
void chopper(Mill& m,V centre,double radius,int id){
    // Left-hand viewpoint looks down the cabin length. Tail and main rotors
    // inherit exactly the same orbit as the fuselage.
    auto flight=[centre,radius,id](const Cue& c){
        double a=(c.calm?.043:.156)*c.t+id*1.738;
        return Transform{centre+aim(a)*radius+Z*(.64*std::sin(.623*c.t+id)),spin(Z,a+pi/2)}
              *Transform{{},spin(X,-.106)};
    };
    auto hull=m.newPart("Search helicopter",flight);
    hull.egg({-.16,0,0},{2.152,.875,.931},iron,19,13);
    hull.egg({1.132,0,.041},{1.378,.903,.883},{0x162730,Finish::Lacquer},18,11);
    hull.egg({.245,0,.843},{1.19,.594,.423},dark,16,8);
    hull.cone({-1.207,0,.16},{-6.041,0,.726},.486,.146,petrol,13);
    hull.bar({-5.69,0,.397},{-6.18,0,1.866},.126,.543,dark);
    hull.bar({-5.18,-.97,.695},{-5.18,.97,.695},.381,.11,iron);
    hull.tube(Z*.891,Z*1.517,.093,bronze);
    hull.tube({-5.997,-.24,1.229},{-5.997,.26,1.229},.117,iron,9);
    for(double k:{-1.,1.}){
        hull.plate({-.459,.856*k,.054},{1.21,.079,1.219},petrol,.032);
        hull.plate({-.42,.902*k,.269},{.873,.036,.471},milky,.016);
        hull.type("POLICE",{-.459,.903*k,-.257},X*-k,Z,.186,cream,.784);
        hull.bend({.519,.632*k,.827},{1.63,1.274*k,.914},{2.417,.12*k,.336},.047,iron);
        hull.bend({2.371,.241*k,.054},{1.171,1.111*k,-.137},{.421,.906*k,-.154},.061,steel);
        hull.line({{-1.922,.963*k,-1.202},{1.278,.963*k,-1.202},{1.649,.963*k,-1.061}},.051,steel);
        for(double x:{-.98,.94})hull.tube({x,.512*k,-.421},{x,.965*k,-1.201},.054,iron);
        hull.orb({-.949,.884*k,.153},.071,k<0?ember:mint,8);
    }
    hull.orb({-6.144,0,1.886},.082,ember,9);
    auto rotor=m.newPart("Rotor",[flight](const Cue& c){
        return flight(c)*about(Z*1.563,Z,c.t*(c.calm?1.42:7.23));
    });
    for(int i=0;i<4;++i){
        auto blade=rotor.offset(Z*1.563,spin(Z,i*pi*.5));
        blade.bar(X*.063,X*4.47+Z*.043,.18,.052,dark);
        blade.plate({4.57,0,.046},{.176,.186,.058},steel);
    }
    auto tail=m.newPart("Tail fan",[flight](const Cue& c){
        return flight(c)*about({-5.995,.289,1.229},Y,c.t*(c.calm?1.48:8.81));
    });
    for(int i=0;i<3;++i)tail.bar({-5.995,.289,1.229},V{-5.995,.289,1.229}+
                            spin(Y,i*2*pi/3).turn(Z)*.746,.054,.131,black);
    auto lamp=m.newPart("Helicopter beam",[flight](const Cue& c){
        return flight(c)*about({1.214,0,-.78},X,.29*std::sin(c.t*.749))*
            about({1.214,0,-.78},Y,.23*std::sin(c.t*1.381));
    },false);
    search(lamp,{1.214,0,-.78},{.2,.47,-1.},2.56,27.2);
}
void scout(Mill& m,int id){
    auto track=[id](const Cue& c){
        V at=dronePlace(id,c.t),to=droneLook(id,c.t);
        return Transform{at,spin(Z,bearing(to-at))};
    };
    auto shell=m.newPart("Retrieval scout",track);
    shell.egg({},{.453,.274,.17},cream);
    shell.egg({.11,0,-.079},{.328,.261,.174},black);
    for(int i=0;i<4;++i){
        V p=aim(pi*.5*i+.71)*.597;
        shell.bar({},p,.063,.047,iron);
        shell.ring(p,Z,.218,.017,black,15);
        shell.tube(p-Z*.052,p+Z*.067,.052,bronze,9);
        shell.orb(p-Z*.063,.04,i%2?mint:ember,8);
    }
    auto rotor=m.newPart("Ducted fans",[track](const Cue& c){
        return track(c)*about({},Z,c.calm?0.:c.t*3.138);
    },false);
    rotor.ring({},Z,.183,.017,steel,12);
    auto beam=m.newPart("Scout search cone",[id](const Cue& c){
        V a=dronePlace(id,c.t),d=droneLook(id,c.t)-a;
        return Transform{a,along(d)};
    },false);
    beam.cone(Z*.111,Z*18.95,.05,8.691,{0xff7a54,Finish::Beam},18);
    beam.light(Z*.183,0xff764e,827.,19.5,Z,24.631);
    beam.tube(Z*.112,Z*.294,.088,ember,12);
}
void beacons(Mill& m,V end){
    for(int i=-1;i<=1;++i){
        V start=end+Y*(1.31*i);
        auto p=m.newPart("The three sweeps",[start](const Cue& c){
            auto sweep=torches(c.t,c.calm);
            return about(start,Z,.717*(sweep.x-.5))*about(start,Y,-.046+sweep.intensity*.155);
        },false);
        p.tube(start,start-X*.392,.212,white);
        p.cone(start,start-X*46.+Z*12.,.223,1.451,{0xffe2a2,Finish::Beam},13);
        p.light(start-X*.51,0xffe6bf,3299.,34.,{-1.,0,.117},12.);
    }
}
void smokestack(Mill& m,V base,double tall,int seed,bool cloud){
    double r=.031*tall;
    auto pos=[&](double u){return base+Z*(tall*u);};
    m.cone(base,pos(1.),r*1.426,r,masonry,12);
    for(double v:{.55,.75,.91,.97}){
        m.tube(pos(v),pos(v+.016),r*(1.527-v*.42),iron,12);
    }
    m.tube(pos(.881),pos(.91),r*1.061,tone(cream,.66),12);
    lighthouse(m,pos(1.01),r*.124);
    if(cloud)vapour(m,pos(1.),1.43*r,seed);
}
}
namespace bte::art {
void cloudDeck(Mill& m,V axis,bool dawn){
    dock::sky(m,axis,dawn);
}
void weather(Mill& m,Room r){
    using namespace dock;
    if(r==Room::Collector){squall(m,{11.,0,9.},8.,10.,5.4,102);return;}
    if(r==Room::Crossing){
        squall(m,{14.,0,.13},64.,33.,11.,336);return;
    }
    if(r==Room::Pursuit){
        cloudDeck(m,{},false);
        squall(m,{14.,0,2.1},71.,31.,21.,1287);
        squall(m,{22.,0,11.},151.,118.,37.,1586);
        squall(m,{92.,0,1.2},62.,31.,16.,1329);
        chopper(m,{36.,8.,19.2},14.22,1);
        chopper(m,{66.,-8.,27.1},16.61,3);
        chopper(m,{-11.,-13.,29.},9.18,2);
    }else if(r==Room::Bridge){
        cloudDeck(m,{},false);
        squall(m,{11.,0,2.4},44.,26.,15.,1681);
        chopper(m,{14.,19.,14.2},11.79,1);
        distantCity(m);
    }
}
}
