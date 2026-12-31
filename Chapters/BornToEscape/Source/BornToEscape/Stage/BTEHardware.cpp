#include "BTEStage.h"
#include "../Core/BTEPerformance.h"
namespace bte::art {
namespace {
V travelAxis(Rig r){
    Pair p=pairFor(r);
    return (p.a-p.b).flat().unit();
}
V latchBase(Rig r){
    auto a=pairFor(r);return a.a+X*.061-Z*(r==Rig::Cuff?.114:.38);
}
Transform push(Rig r,double travel){
    V point=latchBase(r);V d=travelAxis(r);
    double k=travel*(r==Rig::Cuff?.93:.66);
    return about(point,Z.cross(d),k);
}
double angleAt(double t){return -scanSpeed(t)*.481;}
Transform watch(Camera cam,const Cue& c,bool lens){
    const auto& w=c.p().eyes[index(cam)];double t=w.dead?1.55-w.spin:0.;
    V base=cameraSpot(cam)+X*.27;
    auto spinOut=about(base,Z,w.dead?ease(t/1.04)*pi*3.51:angleAt(c.t));
    auto flop=about(base,Y,-.35-ramp(t,.32,1.17)*1.05+std::sin(t*18)*std::exp(-t*2.4)*.27);
    if(lens&&w.dead)flop=flop*Transform{X*(.318*ease(t/.37))};
    return spinOut*flop;
}
}
void mechanism(Mill& m,Rig r){
    Pair p=pairFor(r);
    if(p.launcher)return;
    bool small=r==Rig::Cuff;
    if(!small){
        double dz=r==Rig::Catch?2.6:0.;
        m.plate({p.a.x+.33,p.a.y,(p.a.z+dz)*.5},{.42,.46,p.a.z-dz},petrol,.026);
        m.plate({p.a.x+.06,p.a.y,p.a.z-.31},{.551,.562,.172},iron,.018);
        m.stripe({p.a.x-.222,p.a.y,p.a.z-.305},-Y,Z,.513,.104,hazard,.123);
        pipeRack(m,{p.b.x+.11,p.b.y,dz},p.b+X*.11,.04,iron,2);
        m.tube(p.b+X*.17,p.b,.047,brass);
        m.plate({p.b.x+.075,p.b.y,dz+.035},{.26,.266,.07},iron,.008);
        if(r==Rig::Blower){
            m.tube(p.guide+X*.17-Z*1.62,p.guide+X*.17,.041,iron);
            m.tube(p.guide+X*.193,p.guide-X*.04,.042,brass);
            m.ring(p.guide,X,.108,.021,brass,19);
            for(int i=0;i<5;++i)m.tube(p.guide,p.guide+spin(X,i*2*pi/5.).turn(Y)*.103,.012,steel,7);
        }
    }else{
        m.plate({1.848,-.562,.976},{.352,.267,.033},dark,.007);
        m.tube(p.b-Z*.183,p.b,.031,brass);
    }
    m.ring(p.b,X,small?.053:.083,small?.012:.021,brass,21,-.88,4.06);
    m.orb(p.b-Y*(small?.039:.072),.021,brass,8);
    V base=latchBase(r);
    m.tube(base-Y*.095,base+Y*.095,small?.045:.097,bronze);
    auto moving=m.newPart("Trigger linkage",[r](const Cue& c){return push(r,c.play.mech(r).travel);});
    moving.tube(base,p.a,small?.018:.038,zinc,12);
    moving.orb(p.a,small?.054:.08,red,16);
    moving.ring(p.a-Z*(small?.048:.073),Z,small?.032:.043,.008,brass,14);
    auto held=m.newPart("Load indication",[r](const Cue& c){return hide(!protectedBy(c.p(),r));},false);
    held.orb(base-X*(small?.062:.12),.023,mint,10);
    if(!small)gauge(m,p.a+V{-.117,0,-.664},.101,.61);
}
void watchman(Mill& m,Camera c){
    V a=cameraSpot(c);
    auto body=m.newPart("Gimbal and hood",[c](const Cue& q){return watch(c,q,false);});
    auto optics=m.newPart("Retracting optics",[c](const Cue& q){return watch(c,q,true);});
    auto eye=m.newPart("Tracking indicator",[c](const Cue& q){
        return watch(c,q,true)*hide(q.p().eyes[index(c)].dead);
    },false);
    V mount=a+V{.34,0,.431};
    m.tube(a+X*.272,mount,.056,bronze);
    if(c==Camera::Target){
        m.bar(mount,{12.83,6.45,3.644},.11,.11,brass);
    }else if(c==Camera::Tracker){
        m.tube(mount,{mount.x,-4.2,mount.z+.076},.071,iron);
    }else{
        m.plate({gate-.337,a.y,3.889},{.181,.264,.338},iron,.015);
        m.bar(mount,{gate-.341,a.y,3.846},.104,.128,iron,.014);
        cable(m,mount,{gate-.397,a.y,3.921},.316,black,.024);
    }
    body.plate(a+V{.339,0,0},{.529,.429,.343},cream,.046);
    body.plate(a+V{.287,0,.167},{.752,.478,.075},zinc,.022);
    body.plate(a+V{.067,0,0},{.081,.354,.277},dark,.039);
    for(int k=0;k<6;++k)for(double j:{-1.,1.})body.plate(a+V{.303+k*.039,j*.215,.031},{.014,.011,.116},black);
    optics.tube(a+X*.179,a-X*.051,.138,black,20);
    optics.ring(a-X*.039,X,.156,.014,brass,19);
    optics.egg(a-X*.055,{.046,.126,.126},red);
    eye.orb(a-X*.087,.076,ember);
    eye.light(a-X*.162,0xff421e,22.,1.375);
    eye.ring(a-X*.052,X,.195,.011,ember,26);
    if(c!=Camera::Tracker&&c!=Camera::Target){
        V monitorPos{gate-.514,-3.62,1.678};
        brassFrame(m,monitorPos,{.245,1.061,.75},dark);
        auto staticPanel=m.newPart("Local monitor static",[c](const Cue& q){
            return hide(!q.p().eyes[index(c)].dead);
        },false);
        auto live=m.newPart("Local monitor live",[c](const Cue& q){return hide(q.p().eyes[index(c)].dead);},false);
        live.plate(monitorPos-X*.138,{.017,.934,.612},teal);
        live.text("TRACKING",monitorPos-X*.148,.091,ember,.84);
        for(int k=-7;k<=7;++k)live.plate(monitorPos+V{-.152,.044*k,-.151},{.003,.009,.043+.095*noise(k+30)},cold);
        staticPanel.plate(monitorPos-X*.145,{.013,.937,.615},{0xadc9cd,Finish::Snow});
        staticPanel.text("OFFLINE",monitorPos-X*.162,.103,white,.87);
    }
}
void rubber(Mill& m,const World& w,Rig r){
    auto& s=w.state();auto& h=s.hand;auto& linkage=s.mech(r);
    if(!linkage.tied&&h.rig!=r)return;
    Pair pair=w.anchors(r);double stretch=linkage.travel;
    if(!pair.launcher)pair.a=push(r,stretch).point(pair.a);
    if(h.reverse&&h.rig==r&&!linkage.tied)std::swap(pair.a,pair.b);
    bool placed=linkage.tied||h.mode==Work::Wound;
    bool wrap=linkage.guided||(!linkage.tied&&h.guided);
    auto start=pair.a,end=pair.b;
    double size=r==Rig::Giant?.044:.009;
    bool drawing=loaded(h.mode)&&h.rig==r;
    if(h.rig==r&&!linkage.tied)end=spoolTip(w);
    const bool seat=r==Rig::Giant&&(drawing||s.pose.motion==Motion::Giant);
    // The launch pad snaps forward and returns with a damped overshoot.
    V saddle;
    if(seat){
        auto elapsed=s.pose.elapsed;
        double rebound=std::cos(23.*elapsed)*std::exp(-elapsed*6.4);
        V pocket=pair.centre();
        saddle=drawing?w.pullPoint():pocket+(s.pose.anchor-pocket)*rebound;
        m.plate(saddle,{.109,.642,.304},petrol,.051);
        for(int side:{-1,1}){
            V grip=giantGrip(saddle,int(side>0));
            V stitch=saddle+Y*(.292*side);
            for(int k:{-1,1})m.bar(stitch+Z*(k*.109),grip+Z*(k*.113),.044,.051,lemon,.006);
            m.tube(grip-Z*.127,grip+Z*.127,.039,iron,10);
            m.tube(grip-Z*.084,grip+Z*.084,.044,hazard,10);
            m.tube(stitch-Z*.157,stitch+Z*.157,.022,brass,9);
        }
    }
    double ripple=linkage.ring*.036*std::sin(linkage.ring*74.);
    for(double k:{-1.,1.}){
        V a=start+Z*k*size,b=end+Z*k*size;
        if(seat){
            V left=saddle-Y*.292+Z*k*size,right=saddle+Y*.292+Z*k*size;
            m.bend(a,(a+left)*.5+Z*ripple,left,size,lemon,7);
            m.bend(right,(b+right)*.5+Z*ripple,b,size,lemon,7);
        }else if(drawing||wrap){
            V middle=(drawing?w.pullPoint():pair.guide)+Z*k*size;
            m.bend(a,(a+middle)*.5+Z*ripple,middle,size,lemon,5);
            m.bend(middle,(middle+b)*.5+Z*ripple,b,size,lemon,5);
        }else{
            double sag=placed?(stretch>.1?.003:.018):.14;
            m.bend(a,(a+b)*.5+Z*(ripple-sag),b,size,lemon,14);
        }
    }
    double r0=pair.launcher?.052:.037;
    if(r==Rig::Giant)r0=.151;
    spiral(m,start-Z*size*2,start+Z*size*2,r0,size,2.65,lemon);
    if(placed){
        double u=h.mode==Work::Wound&&h.rig==r?h.wound:1.;
        spiral(m,end-Z*size*2,end+Z*size*2,r0,size,.15+2.5*u,lemon);
    }
    if(drawing&&r!=Rig::Giant)m.orb(w.pullPoint(),ballR,azure,16);
}
void animated(Mill& m,const World& w){
    const auto& s=w.state();
    for(size_t i=0;i<rigs;++i)if(rigRoom(asRig(i))==s.room())rubber(m,w,asRig(i));
    if(s.hand.mode==Work::Selected)m.ring(spoolTip(w),Y.spun(s.yaw),.11,.011,lemon);
    for(auto& b:s.balls)m.orb(b.p,ballR,azure,13);
    auto watchCone=w.scan();
    if(watchCone.active){
        V a=watchCone.start,b=a+watchCone.dir*watchCone.reach;
        double r=watchCone.reach*std::tan(watchCone.angle);
        Ink c{0xf57d58,Finish::Beam};
        m.cone(a,b,.082,r,c,19);
        // Draw the warning on the floor, never a floating rim across the aiming view.
        std::vector<V> rim;
        for(int j=-12;j<=12;++j){
            double turn=std::atan2(watchCone.dir.y,watchCone.dir.x)+j*.026;
            rim.push_back(a.flat()+aim(turn)*(watchCone.reach-.81)+Z*.021);
        }
        m.line(rim,.019,ember,6);
    }
}
Cue cueFor(const World& w,double vocal){
    auto& s=w.state();
    return {s,frame(s.movie,w.options.lowerMotion),s.intro()?s.movie:s.clock.elapsed,w.options.lowerMotion,vocal};
}
}
