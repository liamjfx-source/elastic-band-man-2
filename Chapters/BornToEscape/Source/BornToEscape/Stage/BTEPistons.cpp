#include "BTETesting.h"
namespace bte::art::testhall {
void deck(Mill& m,double left,double right,double width,double z,bool edge){
    double len=right-left;
    V p{left+len*.5,0,z};
    m.plate(p-Z*.218,{len,width,.322},iron,.026);
    int n=int(std::ceil(len/.82));
    for(int j=0;j<n;++j){
        V q{left+(j+.5)*len/n,0,z-.03};
        m.plate(q,{len/n-.009,width,.06},tone(wet,.87+.2*noise(388+j)),.007);
        for(double k:{-1.,1.}){
            m.plate(q+Y*(k*(width*.5-.226))+Z*.031,{len/n-.014,.124,.011},k>0?hazard:peel);
            m.bolt(q+Y*(k*(width*.5-.07))+Z*.03,Z,.016,steel);
        }
    }
    for(double k:{-1.,1.}){
        V at=p+X*(k*(len*.5-.084));
        m.plate(at-Z*.217,{.188,width+.02,.381},dark,.008);
        m.tube(at-Z*.117-Y*width*.5,at-Z*.117+Y*width*.5,.042,bronze);
        for(double sign:{-1.,1.}){
            V pt=at+Y*(width*.5-.389)*sign;
            m.tube(pt-Z*.3,pt-Z*11.,.148,iron,10);
            m.ring(pt-Z*.61,Z,.157,.023,brass,15);
            m.bar(pt-Z*1.77,pt-Z*.369-X*(k*.843),.09,.086,iron);
        }
        if(edge)m.stripe(at+Z*.008,Y,X,width-.02,.189,hazard,.32);
    }
}
void overhead(Mill& m,V at){
    m.tube(at-Y*4.97,at+Y*4.97,.082,brass,24);
    for(double d:{-1.,1.}){
        V clampAt=at+Y*d*2.18;
        m.tube(clampAt-Y*.106,clampAt+Y*.106,.181,dark,17);
        m.tube(clampAt,{clampAt.x,clampAt.y,6.15},.086,iron);
        for(double u:{.119,1.07,2.41,4.46})
            m.tube(at+Y*d*u,at+Y*d*(u+.054),.109,u<2.?mint:bronze,16);
        m.plate(at+Y*d*4.637,{.47,.097,.488},iron,.015);
        for(int j=0;j<8;++j)m.ring(at+Y*d*(.387+.042*j),Y,.085,.013,lemon,16);
    }
}
void pedal(Mill& m,V p,Rig mech,std::string_view name,bool floorStand){
    if(floorStand){
        m.plate({p.x+.221,p.y,p.z*.458},{.124,.18,p.z*.916},iron,.022);
        m.plate({p.x+.221,p.y,.044},{.37,.41,.088},bronze,.011);
        m.bend({p.x+.291,p.y,.042},{p.x+.541,p.y,.034},
               {p.x+.605,p.y,.016},.024,black);
    }
    brassFrame(m,p+X*.139,{.169,.444,.573},petrol);
    m.tube(p+X*.012,p+X*.061,.114,dark,20);
    auto plunger=m.newPart("Local test plunger",[mech](const Cue& c){
        bool held=mech==Rig::None?c.play.clock.falling:c.play.mech(mech).attempt;
        return Transform{X*(held?.026:0.)};
    });
    plunger.tube(p-X*.023,p+X*.014,.092,hazard,22);
    label(m,p+V{.05,0,.179},name,.047,cream);
}
void podium(Mill& m){
    m.plate({1.61,-3.71,.396},{.759,1.215,.792},teal,.029);
    m.plate({1.61,-3.71,.798},{.782,1.24,.076},walnut,.013);
    label(m,{1.22,-3.715,.427},"SPARES",.097,cream);
    supply(m,{1.42,-3.67,.836});
    for(int k:{-1,1}){
        loopSpool(m,{1.67,-3.67+.372*k,.836},.104,.141,k>0?berry:azure);
        m.bolt({1.635,-3.71+.51*k,.843},Z);
    }
}
void compressor(Mill& m){
    cart(m,Room::Press);
    for(double k:{-1.,1.}){
        Rig r=k<0?Rig::West:Rig::East;
        V root{7.739,k*4.682,0};
        m.plate(root+Y*(.089*k)+Z*1.796,{4.21,.211,3.894},dark,.046);
        for(double j:{-1.,1.}){
            double x=root.x+j*1.437;
            pipeRack(m,{x,k*4.497,.175},{x,k*4.497,5.22},.163,iron,4);
            for(double h:{.734,2.78}){
                V q{x,4.673*k,h};
                // Sleeves telescope independently, including the side that gets restrained first.
                auto ram=m.newPart("Pressure piston",[k,r,q](const Cue& c){
                    double len=pressTravel(c.play,r)*4.19;
                    return Transform{q,{},(len+.194)/4.384};
                });
                ram.tube({},-Y*k*4.384,.212,steel,18);
                ram.ring(-Y*k*3.644,Y,.221,.04,bronze,20);
                m.tube(q,q-Y*k*.354,.284,iron,20);
            }
        }
        auto wall=m.newPart(k<0?"West ram":"East ram",[k,r](const Cue& c){
            return Transform{-Y*(k*4.19*pressTravel(c.play,r))};
        });
        wall.plate(root+Z*1.81,{3.88,.662,3.62},tone(iron,1.27),.053);
        V face=root-Y*k*.334;
        wall.plate(face+Z*1.81,{3.18,.054,3.41},dark,.017);
        for(int i=-5;i<=5;++i)wall.plate(face+V{.268*i,-.027*k,1.81},{.127,.021,3.24},iron);
        for(double j:{-1.,1.}){
            V at=face+X*(j*1.733);
            wall.plate(at+Z*1.793,{.284,.063,3.478},black);
            wall.stripe(at+Z*1.793-Y*(k*.039),X,Z,.279,3.469,hazard,.43);
            V end=root+X*(j*1.944);
            wall.plate(end+Z*1.826,{.038,.646,3.503},dark);
            wall.stripe(end+Z*1.826+X*(j*.021),-Y,Z,.627,3.479,hazard,.47);
            for(int n=0;n<4;++n)wall.bolt(end+Z*(.32+n*.945)+X*(j*.037),X*j,.031,zinc);
        }
        m.plate({7.62,k*3.283,.012},{3.927,.088,.024},brass);
        m.light({6.33,k*2.95,2.56},0xff9c58,240.,4.);
    }
    V ctr{7.62,0,.032};
    auto spring=m.newPart("Floating plate",[](const Cue& c){
        return Transform{-Z*(c.play.clock.danger?.027:0.)};
    });
    spring.plate(ctr,{3.811,6.55,.052},tone(steel,.657),.01);
    for(double k:{-1.,1.}){
        spring.stripe(ctr+X*(k*1.76)+Z*.028,Y,X,6.49,.202,hazard,.355);
        spring.plate(ctr+Y*(k*3.139)+Z*.028,{3.4,.077,.006},warm);
    }
    spring.type("TEST",ctr+Z*.032,Y,X,.542,cream);
    m.plate(pressCatch+V{.225,0,-.459},{.263,.413,1.218},teal,.019);
    auto dog=m.newPart("Double catch",[](const Cue& c){
        return about(pressCatch,X,c.play.mech(Rig::West).caught?pi*.5:0.);
    });
    dog.tube(pressCatch+X*.133,pressCatch-X*.05,.112,bronze,19);
    dog.tube(pressCatch,pressCatch+Z*.22,.034,zinc);
    dog.orb(pressCatch+Z*.22,.066,jade);
    label(m,pressCatch+V{.072,0,-.188},"BOTH",.074,cream);
}
void grid(Mill& m){
    pedal(m,laserSwitch,Rig::Laser,"TEST");
    for(double k:{-1.,1.}){
        m.plate({8.14,k*4.18,1.37},{3.76,.891,2.74},dark,.064);
        for(double x:{6.12,7.94,9.76}){
            V post{x,k*3.832,0};
            m.tube(post,post+Z*3.77,.187,iron,15);
            for(int i=0;i<4;++i){
                V p=post+Z*(.28+i*.722);
                m.tube(p-Z*.131,p+Z*.131,.23,bronze,15);
                auto emitter=m.newPart("Emitter drum",[p,k](const Cue& c){
                    return about(p,Y,c.play.safe(Rig::Laser)?0.:k*c.t*1.31);
                });
                emitter.tube(p,p-Y*k*.373,.129,dark);
                emitter.tube(p-Y*k*.373,p-Y*k*.391,.102,ember,15);
                emitter.plate(p+V{.127,-k*.312,0},{.026,.083,.05},cream);
            }
            bulletLamp(m,post+Z*3.229-Y*k*.19,ember);
        }
    }
    // Flexible cut-outs at the measured gap edges, projected all the way down to the floor.
    auto lane=m.newPart("Laser aperture",[](const Cue& c){
        return Transform{Y*laserGap(c.play)};
    },false);
    for(double k:{-1.,1.}){
        lane.plate({8.03,k*.743,.017},{4.728,.071,.011},mint);
        for(int j=0;j<8;++j){
            V p{5.856+.536*j,k*.586,.023};
            lane.bar(p-X*.124,p-Y*.172*k,.045,.019,cream);
        }
    }
    lane.light({8.,0,1.7},0x51dbb1,183.,3.2);
    m.light({7.938,-3.284,1.165},0xfe4320,296.,4.92);
    m.light({9.75,3.143,1.81},0xfe351f,260.,4.54);
}
}
