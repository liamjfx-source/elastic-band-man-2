#include "RailData.h"
#include "RailEntrance.h"
#include "RailPlatforms.h"
#include "R48SurfaceFormat.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace EBMRailPlatforms;
using Ramp=EBMInfra::Ramp;
using EBMRailMotion::dot;
using EBMRailMotion::Basis;
using Box=EBMInfra::Box;
constexpr double Absent=-1.e12;
int samples=0,edges=0,sides=0,turns=0,transferChecks=0;
double maxJoin=0.,maxDeck=0.,minSpace=1.e9;

struct Block
{
    Position c,x,y,z,h;
    bool walk,guard;
    explicit Block(Box b)
    {
        const Basis t({{b.x,b.y,b.z},b.yaw,b.pitch});
        const double cs=std::cos(b.roll/DegPerRad),sn=std::sin(b.roll/DegPerRad);
        c=t.point;
        x=t.forward;
        y=t.right*cs-t.up*sn;
        z=t.right*sn+t.up*cs;
        h={.5*b.length,.5*b.width,.5*b.height};
        walk=EBMInfra::walkable(b);
        guard=EBMInfra::handrail(b);
    }
    double floor(Position p) const
    {
        assert(z.z>.97 && walk);
        const double rise=(h.z-dot(p-c,z))/z.z;
        const Position d=p+Position{0.,0.,rise}-c;
        if(std::abs(dot(d,x))>h.x+1.e-6 || std::abs(dot(d,y))>h.y+1.e-6)return Absent;
        return p.z+rise;
    }
    double separation(Position p)const
    {
        const auto d=p-c;
        const double dx=std::max(0.,std::abs(dot(d,x))-h.x);
        const double dy=std::max(0.,std::abs(dot(d,y))-h.y);
        const double dz=std::max(0.,std::abs(dot(d,z))-h.z);
        return std::sqrt(dx*dx+dy*dy+dz*dz);
    }
};

struct Triangle
{
    Position a,u,v;
    double above(Position p)const
    {
        const auto d=p-a;
        const double det=u.x*v.y-u.y*v.x;
        const double i=(d.x*v.y-d.y*v.x)/det,j=(u.x*d.y-u.y*d.x)/det;
        if(i< -1.e-7 || j< -1.e-7 || i+j>1.0000001)return Absent;
        return a.z+i*u.z+j*v.z;
    }
};

struct Site
{
    Orientation pose;
    std::vector<Triangle> faces;
    std::vector<Block> floor,solid;
    explicit Site(int stop,Orientation p,const R48Surface::Data& terrain,const std::vector<Box>& structures):pose(p)
    {
        // Use the actual integer-coordinate collision faces at the station.
        const auto read=[&](std::uint32_t key)
        {
            const auto& v=terrain.vertices[key];
            return Position{double(v.x),double(v.y),double(v.z)};
        };
        for(const auto& t:terrain.faces)
        {
            Position a=read(t.i);
            if((a-pose.point).length()>4200.)continue;
            faces.push_back({a,read(t.j)-a,read(t.k)-a});
        }
        int guards=0;
        for(const auto& b:structures)
        {
            if(!EBMInfra::blocksWalker(b))continue;
            const Block block(b);
            if((block.c-pose.point).length()>4500.)continue;
            if(block.walk)floor.push_back(block);
            else solid.push_back(block);
            if(block.guard)++guards;
        }
        EBMRailEntrance::build(pose,stop,[&](const EBMRailEntrance::Part& item)
        {
            if(!item.solid)return;
            const auto q=EBMRailEntrance::mount(pose,item.x,item.y,item.z);
            solid.emplace_back(Box{EBMInfra::Finish::Mast,q.x,q.y,q.z,item.length,item.width,
                                   item.height,pose.yaw,0.,0.});
        });
        assert(guards==2 && floor.size()==2 && !faces.empty());
    }
    Position foot(double x,double y)const
    {
        const auto p=pose.platform(x,y,Ramp::surface(y));
        double soil=Absent,deck=Absent;
        for(const auto& f:faces)soil=std::max(soil,f.above(p));
        for(const auto& b:floor)deck=std::max(deck,b.floor(p));
        assert(soil>Absent);
        if(y<=Ramp::Bottom)
        {
            assert(deck>Absent);
            const double err=std::abs(deck-p.z);
            maxDeck=std::max(maxDeck,err);
            assert(err<1.e-5);
        }
        if(y>=Ramp::Bottom)maxJoin=std::max(maxJoin,std::abs(soil-p.z));
        const double top=std::max(soil,deck);
        assert(std::abs(top-p.z)<5.);
        ++samples;
        return {p.x,p.y,top+2.15};
    }
    void clear(Position point)const
    {
        // Cover a 38 x 90 cm player capsule by overlapping 38.33 cm
        // balls along the axis. Half of each interval is at most 5 cm.
        for(const auto& block:solid)
        {
            if((block.c-point).length()>block.h.length()+240.)continue;
            for(int i=0;i<=11;++i)
            {
                const double separation=block.separation(point+Position{0.,0.,38.+104.*i/11.});
                minSpace=std::min(minSpace,separation-38.33);
                assert(separation>38.33);
            }
        }
    }
};

void exits(const Line& route,int stop,const Site& site)
{
    // Check the actual terrain faces around the return sign. A terrain
    // landing can never act as a door and a deck cannot stand in for it.
    using Gate=ReturnGate;
    for(int x=1100;x<=1360;x+=5)
        for(int y=1890;y<=2230;y+=5)
        {
            const auto p=site.foot(x+.03,y+.03);
            const auto expected=stop==0 && x>=1130 && x<1330 && y>=1940 && y<2200 ?
                Gate::Landing:Gate::None;
            assert(returnGate(route,p,-1,0,true,false)==expected);
            assert(returnGate(route,p,-1,1,true,false)==Gate::None);
            assert(returnGate(route,p,-2,0,true,false)==Gate::None);
            assert(returnGate(route,p,0,0,false,true)==Gate::None);
            assert(returnGate(route,p,-1,0,true,true)==Gate::None);
            assert(returnGate(route,p,-1,0,false,false)==Gate::None);
            assert(returnGate(route,p,-1,0,true,false)!=Gate::Platform);
            for(double offset:{-15.,15.})assert(returnGate(route,p+Position{0.,0.,offset},-1,0,true,false)==Gate::None);
            transferChecks+=9;
        }
    for(double door:{-Door,Door})
    {
        const auto at=site.foot(door,Waiting);
        assert(returnGate(route,at,0,0,false,true)==(stop==0?Gate::Platform:Gate::None));
        assert(returnGate(route,at,-1,0,false,true)==Gate::None);
        assert(returnGate(route,at,0,0,true,false)==Gate::None);
        assert(returnGate(route,at,0,0,false,false)==Gate::None);
        transferChecks+=4;
    }
}

void inspect(const Line& route,int n,const Site& site)
{
    exits(route,n,site);
    // The full route from the boarding mark to terrain and back, plus
    // both sides of the walking lane. Check every 2 cm, including lips.
    for(double lateral:{-40.,0.,40.})
    {
        for(double x=Door;x<Ramp::Centre;x+=2.)
            site.clear(site.foot(x,Waiting+lateral));
        Position previous;
        for(double y=Waiting;y<=2180.;y+=2.)
        {
            const Position p=site.foot(Ramp::Centre+lateral,y);
            site.clear(p);
            if(y>Waiting)assert(std::abs(p.z-previous.z)<5.);
            previous=p;
            const Position local=Basis({site.pose.point,site.pose.yaw,0.}).local(p);
            assert(!eligible(local.x,local.y,local.z-58.-local.x*std::tan(site.pose.pitch/DegPerRad)));
            const auto cue=guideToDoor(route,p);
            assert(cue.station==n && cue.side==1);
            assert(cue.aim==(y>448.1 ? Aim::Platform:Aim::DoorMark) || std::abs(y-448.)<.1);
            const Position goal=site.pose.platform(cue.aim==Aim::Platform?Ramp::Centre:Door,Waiting);
            assert((p+cue.delta-goal).length()<.001);
            assert(cue.metres>0. && cue.metres<19.);
            ++edges;
        }
    }
    for(double y=710.;y<=1850.;y+=5.)for(double side:{-1.,1.})
    {
        const auto rail=site.pose.platform(Ramp::Centre+side*116.,y,Ramp::surface(y)+90.);
        bool hit=false;
        for(const auto& block:site.solid)
            if(block.guard && block.separation(rail)<38.)hit=true;
        assert(hit);
        ++sides;
    }
    for(double y:{1950.,2040.,2140.})for(double x=440.;x<=1840.;x+=35.)
    {
        Position p=site.foot(x,y);
        // Follow the advertised heading for 10 cm at a time. Turning
        // toward the door from below the deck would cross the handrail.
        bool reached=false;
        for(int i=0;i<360;++i)
        {
            site.clear(p);
            const auto at=Basis({site.pose.point,site.pose.yaw,0.}).local(p);
            if(eligible(at.x,at.y,at.z-58.-at.x*std::tan(site.pose.pitch/DegPerRad)))
            {
                reached=true;
                break;
            }
            const auto nav=guideToDoor(route,p);
            assert(nav.station==n && nav.side==1 && nav.metres>0.);
            const auto d=nav.delta;
            const auto q=Basis({site.pose.point,site.pose.yaw,0.}).local(p+d*(.10/nav.metres));
            p=site.foot(q.x,q.y);
        }
        assert(reached);
        ++turns;
    }
    for(const auto& off:{site.pose.platform(1230.,1000.,-58.),site.pose.platform(0.,1200.,-58.),
                         site.pose.platform(1230.,2300.,-58.),site.pose.platform(800.,1490.,-20.),
                         site.pose.platform(1230.,1760.,250.),site.pose.platform(1230.,1820.,-160.)})
        assert(guideToDoor(route,off).station==-1);
}

} // namespace

int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    std::ifstream file(argv[1],std::ios::binary);
    assert(file);
    std::vector<unsigned char> bytes(std::istreambuf_iterator<char>{file},{});
    R48Surface::Data surface;
    assert(surface.decode(bytes.data(),bytes.size()));
    const auto track=EBMRailData::makeLine();
    const auto built=EBMRailData::buildStructures();
    assert(track.ready && !built.empty());
    for(int s=0;s<NumStations;++s)inspect(track,s,Site(s,track.station(s),surface,built));
    assert(guideToDoor({},{}).station<0);
    assert(guideToDoor(track,{0.,0.,std::numeric_limits<double>::quiet_NaN()}).station<0);
    std::printf("PASS %d exit checks. ",transferChecks);
    std::printf("PASS six ramp routes, %d surfaces, %d edge checks, %d rail probes, %d approaches. Max join %.3f cm, deck %.6f cm, clearance %.2f cm.\n",
                samples,edges,sides,turns,maxJoin,maxDeck,minSpace);
}
