#include "BTEScreen.h"
namespace bte::ui {
void Layout::collectorCues(const World& w,const Director& d){
    const auto& s=w.state();
    auto& b=s.p.boss;auto warn=threat(s);
    constexpr uint32_t navy=0x081b21,grey=0x95b3b7,white=0xfff4d6,amber=0xffc54d,
        mint=0x73efd4,coral=0xff956f;
    // Keep the bearing inside the clear vertical strip above thumb controls.
    // Unlike a clamped 3-D projection this also works behind the player.
    const V eye=d.lens.eye-origin(Room::Collector),fwd=(d.lens.look-d.lens.eye).unit();
    const V right=Z.cross(fwd).unit(),up=fwd.cross(right);
    Point centre{width*.5,height*.5};
    auto locate=[&](V target,uint32_t tint){
        V to=target-eye;
        double depth=to.dot(fwd);
        double focal=width*.5/std::tan(d.lens.fov*.5*deg);
        Point q=centre+Point{to.dot(right),-to.dot(up)}*(focal/std::max(.01,depth));
        if(depth>.086&&q.x>56&&q.x<width-56&&q.y>201&&q.y<height-312)return q;
        V bearingTo=(target-s.pos).flat();
        double turn=std::atan2(bearingTo.dot(right),bearingTo.dot(fwd.flat().unit()));
        Point out{std::sin(turn),-std::cos(turn)},along{-out.y,out.x};
        q={centre.x+out.x*(centre.x-71.),height*.421+out.y*91.};
        Point tip=q+out*37.;
        for(double side:{-1.,1.}){
            line(tip-out*9.+along*(side*8.),tip,7.,navy);
            line(tip-out*9.+along*(side*8.),tip,3.3,tint);
        }
        return q;
    };
    auto link=[&](Point c,uint32_t colour){
        ring(c-Point{6.,0},8.,3.,colour);ring(c+Point{6.,0},8.,3.,colour);
    };
    bool jam=warn.shape==Threat::Snared||warn.shape==Threat::SocketFree;
    if(!jam){
        Point socket=locate(playerSocket(b.stage)+Z*.596,mint);
        bool hazard=warn.shape!=Threat::Clear;
        const uint32_t tint=warn.linked?mint:(warn.shape==Threat::Stripes?amber:coral);
        Point p=hazard?locate(warn.ground+Z*.34,tint):Point{};
        if(!hazard||(socket-p).length()>64.){
            disc(socket,20.,navy,.91);ring(socket,17.,3.,mint);
            type(socket+Point{0,-9.},std::to_string(b.stage+1),18,29,mint,Align::Middle,true);
        }
        if(!hazard)return;
        disc(p,22.,navy,.92);
        if(warn.linked)link(p,mint);
        else type(p-Point{0,10.},warn.net?"NET":"ARM",16.,36.,tint,Align::Middle,true);
        if(warn.shape==Threat::Stripes){
            for(int i=0;i<12;++i){
                double turn=i*pi/6;
                Point a{std::cos(turn),std::sin(turn)},v{-a.y,a.x};
                line(p+a*20.-v*2.8,p+a*20.+v*2.8,3.,tint);
            }
        }else if(warn.shape==Threat::Corners){
            for(double x:{-1.,1.})for(double y:{-1.,1.}){
                Point q=p+Point{x*22.,y*22.};
                line(q,q-Point{x*12.,0},4.,tint);line(q,q-Point{0,y*12.},4.,tint);
            }
        }else{
            double r=blend(23.,16.,ease(b.clock/clawFinish));
            for(double k:{-1.,1.}){
                Point q=p+Point{k*r,0};
                for(double z:{-1.,1.})line(q,q+Point{k*9.,z*14.},4.,white);
            }
        }
        return;
    }
    // Two-step diagram occupies the same empty corner on all aspect ratios.
    // The timer freezes as soon as the loose end is on the wrist or ring.
    bool plug=warn.shape==Threat::SocketFree;
    Point base{width-281.,174.};
    box({base.x-21,base.y-18,272,93},navy,.94,10.);
    auto loop=base+Point{9.,12.},pin=base+Point{160.,12.};
    link(loop,plug?grey:mint);
    type(base+Point{32,2},"Tie",18,52,plug?grey:white,Align::Left,true);
    line(base+Point{83,13},base+Point{128,13},2.6,amber);
    for(double y:{-1.,1.})line(base+Point{119,13+y*6.},base+Point{128,13},2.7,amber);
    uint32_t active=plug?amber:grey;
    box({pin.x-9,pin.y-4,18,10},active,1.,3.);
    for(double k:{-1.,1.})line(pin+Point{k*4.,-3},pin+Point{k*4.,-12},3.,active);
    line(pin+Point{0,4},pin+Point{0,13},3.,active);
    type(pin+Point{17,-10},"Plug",18,61,plug?white:grey,Align::Left,true);
    box({base.x,base.y+34,229,5},grey,.38);
    box({base.x,base.y+34,229*(plug?1.:warn.remaining),5},plug?mint:amber);
    std::string what=plug?"Plug open":warn.holding?"Time held":std::to_string(int(std::ceil(warn.remaining*snagSeconds)))+" s";
    type(base+Point{113,46},what,16.,229.,white,Align::Middle,true);
}
}
