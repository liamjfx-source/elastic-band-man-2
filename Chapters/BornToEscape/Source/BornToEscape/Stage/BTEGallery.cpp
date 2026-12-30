#include "BTETesting.h"
namespace bte::art {
void gallery(Mill& m,Room r){
    testhall::podium(m);
    const char* titles[]={"CHAMBER","WORKSHOP","PRESS","GRID","EXHAUST","COOLANT",
                          "LIVE FLOOR","FURNACE","LIFT","ARCHIVE"};
    for(double k:{-1.,1.}){
        auto plaque=m.offset({.11,k*4.694,1.521},spin(Z,k*pi*.5));
        label(plaque,{},titles[index(r)],.117,cream);
        label(plaque,{0,0,.384},"L / "+std::to_string(index(r)+1),.074,peel);
        plaque.tube({-.013,-.487,.684},{-.013,.487,.684},.018,white,9);
    }
    if(r==Room::Lift||r==Room::Archive)return;
    for(size_t k=0;k<rigs;++k){
        auto rig=asRig(k);
        if(rigRoom(rig)!=r||sling(rig))continue;
        V socket=pairFor(rig).a;
        int sign=socket.y<0?-1:1;
        V corner{socket.x+.383,sign*4.291,.028};
        m.tube({socket.x+.383,socket.y,.028},corner,.022,black,8);
        m.tube(corner,corner+Z*3.672,.021,black,8);
        brassFrame(m,corner+Z*3.71,{.334,.409,.527},teal);
        bulletLamp(m,corner+V{-.173,0,3.725},warm);
    }
}
void equipment(Mill& m,Room r){
    using namespace testhall;
    for(size_t k=0;k<rigs;++k){
        auto g1=asRig(k);
        if(rigRoom(g1)==r&&!sling(g1))mechanism(m,g1);
    }
    switch(r){
    case Room::Press:compressor(m);break;
    case Room::Laser:grid(m);break;
    case Room::Fan:turbines(m);break;
    case Room::Flood:cistern(m);break;
    case Room::Current:generators(m);break;
    case Room::Furnace:hearth(m);break;
    case Room::Lift:cage(m);break;
    case Room::Archive:records(m);break;
    default:break;
    }
}
void escapeEffects(Mill& m,const World& w){
    const Play& s=w.state();auto& t=s.clock;
    double age=w.options.lowerMotion?.27:t.elapsed;
    uint32_t seed=uint32_t(std::fmod(age,300.)*9);
    switch(s.room()){
    case Room::Laser:{
        double gap=laserGap(s);
        for(double x:{6.12,7.94,9.76})for(double k:{-1.,1.})for(int j=0;j<4;++j){
            V a{x,k*3.446,.28+j*.722};
            // No passable opening while the chopper is rotating.
            V b{x,s.safe(Rig::Laser)?gap+k*.98:0.,a.z};
            m.tube(a,b,.013,ember,6);
            if(s.safe(Rig::Laser))m.orb(b,.033,white,8);
        }
        break;}
    case Room::Current:
        for(int k:{-1,1}){
            V a{4.683,k*4.12,2.16},b{9.348,k*4.12,2.16};
            testhall::arc(m,a,b,.018,seed+k*141);
            testhall::arc(m,b,b-Z*2.513,.014,seed+73-k*82);
            for(double x:{4.28,9.87}){
                V d{x,3.63*k,-.418};
                testhall::arc(m,d,d-Y*k*3.63,.012,seed+k*41+int(x));
            }
        }
        break;
    case Room::Furnace:
        if(!s.safe(Rig::Burner))testhall::sparks(m,{7.721,1.062,1.318},age,1.49,m.detail?29:8);
        break;
    case Room::Lift:
        if(t.falling&&!s.safe(Rig::Catch)){
            for(double k:{-1.,1.})testhall::sparks(m,{3.76,k*4.362,3.294},age,2.77,m.detail?19:6);
        }
        break;
    case Room::Archive:{
        V a{7.153,-1.597,1.129},b{7.153,-1.199,1.129};
        double draw=s.p.prototype?.127*(.5+.5*std::sin(age*4.73)):0.;
        m.line({a,blend(a,b,.5)-X*draw,b},.008,lemon,7);break;}
    default:break;
    }
}
}
