#include "RailData.h"
#include "RailEnds.h"
#include "RailCamera.h"
#include "R48SurfaceFormat.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace EBMRailEnds;
using EBMRailMotion::dot;
using EBMRailCamera::Head;
constexpr Position Up{0.,0.,1.};

struct Bounds
{
    Basis frame;
    Position h;
    explicit Bounds(const Part& b):frame(b.pose),h(b.size*.5){}
    double radius(Position axis) const
    {
        return std::abs(dot(axis,frame.forward))*h.x+std::abs(dot(axis,frame.right))*h.y+
               std::abs(dot(axis,frame.up))*h.z;
    }
    bool meets(const Bounds& b) const
    {
        // Shared right vector. Only the slope changes within one terminal.
        for(auto axis:{frame.forward,frame.right,frame.up,b.frame.forward,b.frame.up})
            if(std::abs(dot(b.frame.point-frame.point,axis))>radius(axis)+b.radius(axis)+1.e-5)return false;
        return true;
    }
    bool intersects(Position from,Position to,double inflate) const
    {
        double lo=0.,hi=1.;
        const auto clip=[&](double s,double t,double d)
        {
            d+=inflate;
            if(std::abs(t-s)<1.e-8)return std::abs(s)<=d;
            double a=(-d-s)/(t-s),b=(d-s)/(t-s);
            if(a>b)std::swap(a,b);
            lo=std::max(lo,a);
            hi=std::min(hi,b);
            return lo<=hi;
        };
        const auto a=frame.local(from),b=frame.local(to);
        return clip(a.x,b.x,h.x) && clip(a.y,b.y,h.y) && clip(a.z,b.z,h.z);
    }
};

double level(const R48Surface::Data& ground,Position p)
{
    const auto read=[&](std::uint32_t i)
    {
        const auto& v=ground.vertices[i];
        return Position{double(v.x),double(v.y),double(v.z)};
    };
    for(const auto& face:ground.faces)
    {
        Position a=read(face.i);
        if(std::abs(a.x-p.x)>2000. || std::abs(a.y-p.y)>2000.)continue;
        const auto u=read(face.j)-a,v=read(face.k)-a,d=p-a;
        const double det=u.x*v.y-u.y*v.x;
        const double s=(d.x*v.y-d.y*v.x)/det,t=(d.y*u.x-d.x*u.y)/det;
        if(s>=-1.e-7 && t>=-1.e-7 && s+t<=1.0000001)return a.z+s*u.z+t*v.z;
    }
    assert(false);
    return std::numeric_limits<double>::quiet_NaN();
}

bool contact(const std::vector<EBMInfra::Box>& boxes,Position p,EBMInfra::Finish kind)
{
    for(const auto& b:boxes)
    {
        if(b.finish!=kind || std::abs(p.x-b.x)>850. || std::abs(p.y-b.y)>850.)continue;
        const auto q=Basis({{b.x,b.y,b.z},b.yaw,b.pitch}).local(p);
        if(std::abs(q.x)<=b.length*.5+.03 && std::abs(q.y)<=b.width*.5+.03 &&
           std::abs(q.z)<=b.height*.5+.03)return true;
    }
    return false;
}

void check(int s,const Line& line,const R48Surface::Data& ground,const std::vector<EBMInfra::Box>& boxes)
{
    Orientation edge;
    assert(alignment(line,s,edge));
    const Basis outer(edge),station(line.station(s));
    const double side=s?1.:-1.;
    std::vector<Bounds> bounds;
    std::vector<bool> support;
    int shoes=0,facing=0,lights=0,wires=0,masts=0,contacts=0;
    assert(build(line,s,[&](const Part& p)
    {
        const Basis frame(p.pose);
        assert(p.pose.point.finite() && p.size.x>0. && p.size.y>0. && p.size.z>0.);
        assert(dot(frame.right,outer.right)>.9999999);
        const auto offset=station.local(p.pose.point);
        bounds.emplace_back(p);
        assert(side*offset.x-bounds.back().radius(station.forward)>2800.);
        assert(std::abs(offset.y)+bounds.back().radius(station.right)<250.);
        if(p.role==Role::Shoe)
        {
            ++shoes;
            assert(p.solid);
            for(double x:{-129.,-65.,0.,65.,129.})
                assert(contact(boxes,frame.world({x,0.,-p.size.z*.5}),EBMInfra::Finish::Rail));
        }
        else if(p.role==Role::RedLight)
        {
            ++lights;
            assert(p.paint==Paint::EndRed && !p.solid);
            facing+=int(offset.y>0.);
        }
        else if(p.role==Role::Clamp)
        {
            ++wires;
            assert(contact(boxes,frame.world({0.,0.,-8.9}),EBMInfra::Finish::Wire));
        }
        else if(p.role==Role::Contact)
        {
            ++contacts;
            // The last rail segment has a slightly different measured
            // grade from the platform. Require an exact local fit and
            // <2 mm discrepancy if extrapolated from the stopped cab.
            const auto pad=outer.local(p.pose.point);
            assert(p.solid && std::abs(pad.z-Coupling)<1.e-7 && std::abs(pad.y)<1.e-7);
            assert(std::abs(offset.z-Coupling)<.20 && std::abs(offset.y)<.15);
        }
        else if(p.role==Role::Foot)
        {
            ++masts;
            assert(p.solid && std::abs(dot(frame.up,Up)-1.)<1.e-8);
            for(double dx:{-22.,0.,22.})
            for(double dy:{-22.,0.,22.})
            {
                const auto at=frame.world({dx,dy,-p.size.z*.5});
                const double buried=level(ground,at)-at.z;
                assert(buried>18. && buried<35.);
            }
        }
        support.push_back(p.role==Role::Foot || p.role==Role::Shoe);
    }));
    assert(bounds.size()==(s?54u:53u));
    assert(shoes==2 && masts==1 && lights==2 && wires==2 && contacts==1 && facing==1);
    // Attach every bolt, visor and cap to a member resting on rail or soil.
    for(std::size_t pass=0;pass<bounds.size();++pass)
        for(std::size_t i=0;i<bounds.size();++i)
            if(support[i])
                for(std::size_t j=0;j<bounds.size();++j)
                    if(!support[j] && bounds[i].meets(bounds[j]))support[j]=true;
    for(std::size_t i=0;i<bounds.size();++i)
    {
        if(!support[i])std::fprintf(stderr,"Floating part %zu at %d\n",i,s);
        assert(support[i]);
    }

    double minimum=1.e9;
    int rays=0;
    // Sweep a conservative end plane 10 cm beyond POLARIS' longest
    // coupling through the final 45 m of both departure and arrival.
    for(int cm=0;cm<=4500;cm+=5)
    {
        const double d=line.stop[s]-side*cm;
        for(const bool uphill:{false,true})
        {
            const Basis car(line.coach(d,uphill));
            for(const auto& box:bounds)
            {
                const double space=side*car.local(box.frame.point).x-box.radius(car.forward)-1740.;
                minimum=std::min(space,minimum);
            }
        }
        if(cm>300 || cm%100!=0)continue;
        const Basis anchor(line.centre(d));
        const auto focus=anchor.point+Up*200.;
        for(int way:{-1,1})for(int angle=-180;angle<180;angle+=2)
        for(double tilt:{-12.,0.,20.,49.})for(double step:{0.,4.,8.})
        {
            Head head;
            head.input(Head::Chase,double(angle)/.22,-tilt/.22,step,0.,0.,0.,.1);
            head.advance(5.);
            const auto eye=focus+anchor.world(head.offset(way))-anchor.point;
            // 24 cm is the UE camera sphere radius. Expanding all three
            // axes also encloses the rounded corners of the swept shape.
            for(const auto& box:bounds)assert(!box.intersects(focus,eye,24.));
            ++rays;
        }
    }
    assert(minimum>1000. && minimum<1350.);
    std::printf("PASS stop %d, %zu supported parts, 9 ground samples, 10 rail contacts, 2 wire ends, "
                "%d camera sweeps. Minimum beyond cab envelope %.2f cm.\n",s,bounds.size(),rays,minimum);
}
}

int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    std::ifstream f(argv[1],std::ios::binary);
    assert(f);
    std::vector<unsigned char> bytes(std::istreambuf_iterator<char>{f},{});
    R48Surface::Data ground;
    assert(ground.decode(bytes.data(),bytes.size()));
    const auto line=EBMRailData::makeLine();
    const auto civil=EBMRailData::buildStructures();
    check(0,line,ground,civil);
    check(5,line,ground,civil);
    const auto reject=[](const Part&){assert(false);};
    for(const int s:{-1,1,2,3,4,6})assert(!build(line,s,reject));
    assert(!build({},0,reject));
    auto wrong=line;
    wrong.stop.front()=2600.;
    assert(!build(wrong,0,reject));
    wrong=line;
    wrong.vertices.back()=line.at(line.arc.back()-250.);
    assert(!build(wrong,5,reject));
}
