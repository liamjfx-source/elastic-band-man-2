#include "BTEHarbour.h"
namespace bte::art {
namespace {
using namespace dock;
void shop(Mill& m){
    // Do not seal the shop front. Its opening and shutter share the exact
    // walk and search-ray silhouette from the pursuit collision layout.
    m.plate({18.484,-8.43,-8.274},{4.974,.17,3.454},masonry,.019);
    for(double x:{16.02,20.976})m.plate({x,-6.772,-8.274},{.179,3.443,3.454},soot,.02);
    for(double x:{16.738,20.29}){
        m.plate({x,-5.094,-8.311},{1.379,.15,3.376},petrol,.018);
        m.plate({x,-5.001,-8.198},{1.175,.053,1.811},tone(milky,.543));
        for(double z:{-7.305,-7.816,-9.109})m.plate({x,-4.961,z},{1.263,.067,.076},bronze);
        m.plate({x,-4.959,-8.199},{.059,.059,1.782},iron);
        m.plate({x,-4.991,-9.141},{1.364,.312,.081},walnut);
        for(int j=0;j<5;++j){
            V pt{x-.51+j*.257,-4.985,-9.556};
            m.plate(pt,{.191,.067,.53},tone(teal,.814+.45*noise(43+j)),.007);
        }
    }
    m.plate({18.468,-6.736,-6.45},{5.16,3.502,.186},wet);
    // The ribs disappear into the box over the lintel, in step with the
    // shutter's actual moving occluder. Nothing floats above the roof.
    for(int j=0;j<25;++j){
        auto slat=m.newPart("Rolled steel",[j](const Cue& c){
            double lift=openingHeight(c.play.clock)+(j+.5)*.127;
            return Transform{{18.528,slatFront,-10.+lift},{},lift<winding?1.:0.};
        });
        slat.plate({},{2.315,.095,.122},tone(iron,.821+.043*(j%5)),.014);
        slat.tube({-1.144,0,-.054},{1.144,0,-.054},.016,steel,7);
        if(!j)slat.plate({0,.002,.016},{2.387,.142,.081},hazard);
        if(j==10||j==11){
            slat.plate({0,-.049,0},{1.027,.017,.121},teal);
            slat.plate({0,.049,0},{1.027,.017,.121},teal);
            for(int k:{-1,1})slat.bar({-.071,.063*k,.055},{.071,.063*k,-.055},.023,.014,cream);
        }
    }
    for(int side:{-1,1}){
        V rail{18.528+1.152*side,slatFront,-10.};
        m.plate(rail+Z*1.588,{.087,.181,3.177},iron,.011);
        m.tube(rail+V{0,.105,.023},rail+V{0,.105,3.19},.018,brass,8);
    }
    m.plate({18.525,slatFront,-6.729},{2.555,.43,.525},soot,.042);
    m.plate({18.468,-4.934,-6.897},{5.24,.317,.716},petrol,.031);
    m.type("HOOK  /  SAIL  /  ROPE",{18.468,-4.768,-6.867},-X,Z,.229,warm,.831);
    m.light({18.129,-4.536,-7.013},0xffbc79,173.,4.274);
    V rack{18.355,-7.845,-10.};
    auto bench=m.offset(rack,spin(Z,-pi*.5));
    station(bench,{},2.438,.727,jade);
    teacup(bench,{-.062,.781,.961});vise(bench,{-.25,-.617,.961});
    loopSpool(bench,{.169,.576,.959},.095,.223,lemon);
    pliers(bench,{-.139,.141,.966});
    for(int i=0;i<9;++i){
        V root{.329,.707-.181*i,1.861};
        bench.tube(root,root-X*.212,.009,brass,7);
        for(int k=0;k<3+(i%3);++k)
            bench.ring(root+V{-.104+.018*k,0,-.133},X,.138,.009,
                       i%2?tone(cream,.72):walnut,13);
    }
    locker(bench,{0,-1.704,0},6,1,teal);
    V chalk{18.14,-7.39,-8.954};
    auto map=m.offset(chalk+V{0,-.092,.257},spin(Z,-pi*.5));
    map.plate({},{.034,.614,.42},sheet,.013);
    std::vector<V> line;
    for(int i=0;i<=12;++i)line.push_back({-.027,-.257+.04*i,.037*std::sin(i*.794)});
    map.line(line,.015,azure,5);
    map.text("CANAL   >",{-.025,0,.126},.064,black);
    map.text("BRIDGE",{-.025,0,-.121},.055,red);
    map.tube({0,.164,-.196},{0,.164,-.342},.031,bronze);
    m.tube(tallyWheel-Z*1.194,tallyWheel,.031,brass);
    auto handle=m.newPart("Ratchet wheel",[](const Cue& c){
        return about(tallyWheel,Y,c.play.clock.shutter*3.75*pi);
    });
    wheel(handle,tallyWheel,-Y,.171,red);
    handle.tube(tallyWheel+X*.142,tallyWheel+X*.142-Y*.126,.026,brass);
    m.bend(tallyWheel,tallyWheel+Z*1.88,{19.78,slatFront,-6.688},.012,black);
    for(int j=0;j<3;++j){
        V tip{16.51+j*.473,-4.213,-9.989};
        for(int k:{-1,1})m.bar(tip,tip-X*.219+Y*(.218*k),.056,.012,tone(cream,.84));
    }
    keyLight(m,{18.751,-6.603,-6.961},.32,warm);
    m.light({18.493,-6.571,-7.151},0xffd886,216.,3.433,{0,0,-1},60.);
}
void cornice(Mill& m,V centre,double w,double d,int idx){
    V top=centre+Z*roofZ(centre);
    double height=10.+top.z;
    auto shell=m.offset(centre-Z*10.);
    // The top slab is a flat structural deck through its whole signed footprint.
    shell.plate({0,0,height*.5-.094},{w,d,height-.188},idx%2?soot:masonry);
    shell.plate(Z*(height-.091),{w,d,.182},roofTile,.011);
    for(int side=0;side<4;++side){
        double span=side%2?w:d,depth=side%2?d:w;
        auto wall=shell.offset({},spin(Z,side*pi/2.));
        V edge{-depth*.5,0,0};
        wall.plate(edge+Z*(height-.232),{.117,span,.173},iron);
        wall.plate(edge+Z*.349,{.11,span,.694},wet);
        int bays=std::max(2,int(span/1.824));
        for(int f=0;f<3;++f){
            V lower=edge-X*.016+Z*(.873+(height-.9)*f/3.);
            double ht=(height-1.45)*.196;
            if(f)wall.plate(lower-Z*.517,{.17,span+.128,.114},lightSteel);
            for(int j=0;j<bays;++j){
                int id=j+f*123+idx*15+312*side;
                double width=span*.643/bays;
                auto window=wall.offset(lower+Y*(span*((j+.5)/bays-.5)));
                window.plate(Z*(ht*.5),{.037,width,ht},tone(milky,.296+.817*noise(id)),.004);
                window.plate({-.034,0,-.073},{.189,width+.26,.146},wet);
                for(int k=-1;k<=1;++k){
                    window.plate({-.052,width*k*.49,ht*.5},{.062,k?.068:.031,ht},iron);
                    window.plate({-.049,0,ht*(.5+.488*k)},{.062,width,.059},iron);
                }
                if(!f&&id%2)for(int n=0;n<3;++n){
                    double z=ht*(.18+n*.29);
                    window.bar({-.113,-width*.553,z},{-.114,width*.553,z+.247*std::sin(3.*id+n)},.197,.049,walnut);
                }
            }
        }
        for(double y:{-.433,.425})wall.tube(edge+V{-.068,span*y,.149},edge+V{-.068,span*y,height-.211},.066,iron,8);
    }
    for(int k=0;k<12;++k){
        auto p=top+V{(noise(k+idx+144)-.5)*.68*w,(noise(k+172)-.5)*.71*d,.002};
        m.egg(p,{.09+.344*noise(k+344),.048+.13*noise(k+2),.003},runnel,9,5);
    }
    for(int i=0;i<3;++i){
        V p=top+V{w*.371,.317*(i-1),.015};
        m.bar(p-X*.32-Y*.242,p+X*.031,.069,.017,hazard);
        m.bar(p-X*.32+Y*.242,p+X*.031,.069,.017,hazard);
    }
}
void cistern(Mill& m,V pos,double h){
    auto stand=m.offset(pos);
    for(int k:{-1,1})for(int j:{-1,1}){
        V p{.464*k,.464*j,0};
        stand.bar(p,p+Z*(h*.324),.073,.082,iron);
        stand.bar(p,p-X*(.911*k)+Z*(h*.317),.051,.062,bronze);
    }
    stand.plate(Z*(h*.317),{1.331,1.33,.096},iron,.027);
    stand.tube(Z*(h*.316),Z*(h*.944),.633,walnut,19);
    for(int j=0;j<20;++j){
        V r=aim(j*pi*.1)*.626;
        stand.tube(r+Z*(h*.331),r+Z*h*.941,.023,tone(oak,.656+.423*noise(j)),6);
    }
    for(double v:{.376,.694,.921})stand.ring(Z*(h*v),Z,.671,.026,iron,22);
    stand.cone(Z*(h*.949),Z*h,.682,.093,petrol,18);
    stand.tube({0,-.58,.052},{0,-.58,h*.649},.05,bronze,10);
    wheel(stand,{-.196,-.62,.278},-X,.097,red);
    stand.orb({0,0,h+.064},.063,ember);
}
void awning(Mill& m){
    auto cloth=m.newPart("Wet spring awning",[](const Cue& c){
        auto& s=c.play;
        double pulse=s.pose.motion==Motion::Bounce?
            std::sin(s.pose.elapsed*19.)*std::exp(-s.pose.elapsed*4.24):0.;
        return Transform{Z*(-.39*pulse)};
    }).offset(canopy);
    for(int j=0;j<14;++j){
        auto sheet1=cloth.offset({.0,-2.66+.38*j,0});
        Ink dye=j%2?Ink{0xaf2822,Finish::Cloth}:Ink{0xe7d7b5,Finish::Cloth};
        sheet1.cloth(11,4,3.944,.38,dye,[](double u,double v){
            return V{(u-.5)*3.944,.38*v,.035*std::sin(pi*v)+.128*(u-.5)};
        });
        sheet1.cloth(9,2,.38,.21,dye,[](double u,double v){
            return V{-1.972,.38*u,-.061-v*(.149+.081*std::sin(pi*u))};
        });
        sheet1.tube({-1.965,0,-.065},{1.95,0,.064},.015,cream,6);
    }
    for(int k:{-1,1}){
        V support=canopy+V{2.01,k*2.61,.036};
        m.tube(support,support-Z*6.41,.06,iron,10);
        m.bar(support-Z*1.467,support-X*3.95,.076,.078,bronze);
        m.bend(support-X*3.945,support-X*1.981+Z*.431,support,.026,iron);
    }
    m.tube(canopy+V{-1.964,-2.671,-.097},canopy+V{-1.964,2.67,-.097},.031,brass);
    m.light(canopy+Z*.66,0xffab67,146.,3.22);
    m.tube({21.923,.131,-9.852},gutter,.101,copper,11);
    for(int i=0;i<8;++i)m.ring(gutter-Z*(i+1),Z,.108,.018,iron,10);
    m.tube(gutter-Y*.96,gutter+Y*.91,.101,brass,11);
    m.tube(gutter-Y*.46,gutter+Y*.46,.111,hazard,11);
    for(int k:{-1,1})m.ring(gutter+Y*k*.429,Y,.114,.019,mint,14);
}
void route(Mill& m){
    m.plate({21.49,0,-10.27},{48.44,18.048,.54},wet);
    river(m,{26.271,14.852,-11.16},78.,11.46,runnel,false);
    for(int s:{-1,1}){
        double y=8.981*s;
        for(int j=0;j<26;++j){
            V p{-1.131+1.832*j,y,-10.};
            m.plate(p+Z*.053,{1.792,.184,.114},steel,.006);
            if(s>0)m.tube(p,p+Z*.785,.031,iron,6);
            if(j%4==0)lampPost(m,p);
            if(j%3==0){
                V a=p+V{0,-3.312*s,.012};
                m.bar(a,a+V{.461,.312,.0},.093,.01,cream);
                m.bar(a,a+V{.461,-.312,.0},.093,.01,cream);
            }
        }
        if(s>0)m.tube({-2.4,y,-9.19},{46.2,y,-9.19},.048,iron);
        for(int j=0;j<8;++j){
            auto block=m.offset({1.23+j*6.87,s*(s<0?14.18:24.47),-10.},spin(Z,.5*pi*s));
            harbourBlock(block,160+j+2*s,{8.711,6.662,7.89+noise(j+37*s)*8.19},true);
        }
    }
    for(int j=0;j<34;++j){
        double z=-2.43-.227*j;
        m.plate({37.9425+j*.165,0,(z-10.957)*.5},{.165,6.04,z+10.957},roofTile,.01);
        m.plate({38.013+j*.165,0,z+.002},{.024,5.96,.005},j%5?peel:hazard);
    }
    for(int j:{-1,1}){
        V p{37.827,2.78*j,-2.37},q{43.53,2.78*j,-10.};
        m.bar(p,q,.127,.09,iron);
        m.tube(p+Z,q+Z,.037,brass);
        for(int k=0;k<=9;++k){
            V a=blend(p,q,k/9.);
            m.tube(a,a+Z,.031,iron,7);
        }
    }
}
}
void cityChase(Mill& m){
    using namespace dock;
    route(m);shop(m);
    cornice(m,{2.18,0,0},8.03,7.03,1);
    cornice(m,{13.3,0,0},4.32,6.32,2);
    cornice(m,{24.96,0,0},5.86,6.417,3);
    cornice(m,{34.42,0,0},6.91,5.8,4);
    cistern(m,{13.456,-2.25,-1.09},1.93);cistern(m,{25.896,2.03,-1.14},2.5);
    trains(m,{16.,20.,-2.01},0.,false);
    cranes(m,{8.73,10.96,-11.91},10.96,-pi*.5,18.615);
    for(int s:{-1,1}){
        V a=craneHook+Y*.172*s;
        m.tube(a,a+Z*3.7,.027,iron,8);
        m.tube(a,a+Z*.466,.098,hazard);
    }
    m.tube(craneHook-Y*.31,craneHook+Y*.31,.063,hazard,12);
    m.ring(craneHook-Z*.186,Y,.247,.046,brass,18,-.73,4.425);
    m.light(craneHook-Z*.477,0xffb56a,107.,4.717);
    awning(m);
    for(int i=0;i<2;++i)scout(m,i);
    // In this set sea level is ten metres below the roof. The far deck
    // continues at the same absolute datum as the playable bridge.
    auto far=m.offset({45.,0,-10.});
    for(int k:{-1,1}){
        for(int i=0;i<19;++i){
            V at{5.63*i,5.71*k,0};
            far.tube(at-Z*1.52,at+Z*(4.+.004*std::pow(i*5.63-43.,2.)),.141,petrol,9);
            far.orb(at+Z*1.82,.101,warm,7);
        }
        V crest{29.81,k*5.85,15.64};
        far.bar(crest,crest.flat(),1.17,1.241,petrol);
        far.bend({0,k*5.86,8.31},{13.,5.86*k,1.93},crest,.14,iron,17);
        far.bend(crest,{52.,5.86*k,-4.},crest+X*45.,.14,iron,17);
    }
    far.plate({45.76,0,-.31},{91.52,11.29,.62},wet);
    far.plate({29.81,0,14.522},{1.317,12.061,1.53},petrol);
    far.text("FREEDOM BRIDGE",{29.122,0,14.467},.57,warm);
    beacons(m,{61.68,0,-7.36});
    m.light({44.07,0,-7.16},0xffcd79,652.,8.317);
    auto foundry=m.offset({84.12,-19.43,-10.});hall(foundry,34.31,24.1,false);
    for(int i=0;i<14;++i)smokestack(m,{.25+i*4.741,i%2?34.51:-27.63,-10.},15.14+noise(i+42)*16.1,i,i%5==0);
    for(int i=0;i<4;++i){
        V vent{i*9.671+2.311,i%2?10.606:-9.981,-8.942};
        steamPipe(m,vent,iron);vapour(m,vent+Z*1.127,.872,233+i);
    }
}
}
