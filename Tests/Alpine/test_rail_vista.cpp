// Exercise the two in-car views against the same fitted surface, artist
// stock, catenary, covers and forest used by the trial. CPU geometry only.
#include "RailVista.h"
#include "RailData.h"
#include "R48StockFormat.h"
#include "R48SurfaceFormat.h"
#include "R48ForestFormat.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>

namespace
{
using namespace EBMRailVista;
using EBMRailMotion::Basis;
using EBMRailMotion::dot;
using EBMRailPlatforms::PassengerCar;

template<class T> T read(const std::filesystem::path& path)
{
    std::ifstream f(path,std::ios::binary);
    const std::vector<char> buf{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
    T decoded;
    assert(decoded.decode(buf.data(),buf.size()));
    return decoded;
}

Position cross(Position a,Position b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

struct Triangle
{
    Position a,b,c;
    bool glass;
    bool hit(Position origin,Position dir) const
    {
        const auto p=cross(dir,c-a);
        const double det=dot(b-a,p);
        if(std::abs(det)<1.e-8)return false;
        const auto t=origin-a;
        const auto u=dot(t,p)/det;
        if(u<0. || u>1.)return false;
        const auto q=cross(t,b-a);
        const double v=dot(dir,q)/det;
        return v>=0. && u+v<=1. && dot(c-a,q)/det>0.;
    }
};

std::vector<Triangle> window(const R48StockFormat::Data& stock,PassengerCar car)
{
    std::vector<Triangle> bay;
    for(const auto& layer:stock.sections)
    {
        if(static_cast<int>(layer.part)!=car.part())continue;
        const auto vertex=[&](std::size_t n)
        {
            const auto& p=layer.points[layer.indices[n]];
            return Position{p.x,p.y,p.z};
        };
        for(std::size_t n=0;n<layer.indices.size();n+=3)
        {
            const auto a=vertex(n),b=vertex(n+1),c=vertex(n+2);
            // All stock is inside the tested half-car's side sheet here.
            if(std::max({a.y,b.y,c.y})>=56. && std::max({a.z,b.z,c.z})>=201.)
                bay.push_back({a,b,c,layer.kind==1});
        }
    }
    return bay;
}

struct Wall
{
    Basis frame;
    Position half;
    double radius,roll;
};
std::vector<Wall> obstructions()
{
    std::vector<Wall> solids;
    for(const auto& part:EBMRailData::buildStructures())
    {
        const auto radius=.5*Position{part.length,part.width,part.height}.length();
        if(part.z+radius<-46000.)continue;
        solids.push_back({Basis({{part.x,part.y,part.z},part.yaw,part.pitch}),
                          {part.length*.5,part.width*.5,part.height*.5},radius,part.roll});
    }
    return solids;
}

struct Edge
{
    Position a,b;
};
double cross2(Position a,Position b) {return a.x*b.y-a.y*b.x;}

// Gather the surveyed terrain edges in the fan from the summit to all
// trial eyes. Each projected triangle is planar, so testing each crossed
// edge suffices for the full intervening surface, irrespective of density.
std::vector<Edge> terrain(const R48Surface::Data& mesh)
{
    std::vector<Edge> edges;
    bool found=false;
    const auto vertex=[&](std::uint32_t index)
    {
        const auto& v=mesh.vertices[index];
        const Position p{double(v.x),double(v.y),double(v.z)};
        if((p-Summit).length()==0.)found=true;
        return p;
    };
    const auto add=[&](Position a,Position b)
    {
        const auto p=a-Summit,q=b-Summit;
        if(std::max(a.x,b.x)<Summit.x || std::min(a.x,b.x)>180000. ||
           std::max(p.y+.40*p.x,q.y+.40*q.x)<0. ||
           std::min(p.y+.19*p.x,q.y+.19*q.x)>0.)return;
        edges.push_back({a,b});
    };
    for(const auto& f:mesh.faces)
    {
        const auto a=vertex(f.i),b=vertex(f.j),c=vertex(f.k);
        add(a,b);add(b,c);add(c,a);
    }
    assert(found && !edges.empty());
    return edges;
}

double skyline(const std::vector<Edge>& edges,Position origin)
{
    const auto dir=Summit-origin;
    assert(origin.x<180000. && dir.x<0. && dir.y>-.19*dir.x && dir.y<-.40*dir.x);
    const double horizontal=std::hypot(dir.x,dir.y);
    double nearSlope=-1.;
    int hits=0;
    for(const auto& e:edges)
    {
        const auto width=e.b-e.a;
        const double det=cross2(dir,width);
        if(std::abs(det)<1.e-8)continue;
        const double u=cross2(e.a-origin,dir)/det;
        if(u<0. || u>1.)continue;
        const double t=cross2(e.a-origin,width)/det;
        if(t<=0. || t>=1.-1.e-9)continue;
        const double level=e.a.z+width.z*u-origin.z;
        assert(t*dir.z>level);
        if(t<=.72)nearSlope=std::max(nearSlope,level/(t*horizontal));
        ++hits;
    }
    assert(hits>50);
    return (std::atan(dir.z/horizontal)-std::atan(nearSlope))*DegPerRad;
}

bool intersects(const Wall& wall,Position origin,Position dir)
{
    const auto v=wall.frame.point-origin;
    const double along=std::max(0.,dot(v,dir));
    if(dot(v,v)-along*along>wall.radius*wall.radius)return false;
    if(wall.roll!=0.)return true; // conservative for sloped ramp pieces
    const auto o=wall.frame.local(origin),d=wall.frame.local(wall.frame.point+dir);
    double lo=0.,hi=1.e6;
    const auto axis=[&](double x,double step,double width)
    {
        if(std::abs(step)<1.e-10)return std::abs(x)<=width;
        const double a=(-width-x)/step,b=(width-x)/step;
        lo=std::max(lo,std::min(a,b));
        hi=std::min(hi,std::max(a,b));
        return lo<=hi;
    };
    return axis(o.x,d.x,wall.half.x) && axis(o.y,d.y,wall.half.y) && axis(o.z,d.z,wall.half.z);
}

int geometry(const Line& line,const std::filesystem::path& input)
{
    const auto edges=terrain(read<R48Surface::Data>(input));
    const auto stock=read<R48StockFormat::Data>(input.parent_path()/"POLARIS.r48v");
    const auto woods=read<R48Forest::Stand>(input.parent_path()/"R48Forest.r48f");
    const auto structures=obstructions();
    double treetops=-1.e6;
    for(const auto& t:woods.rows)treetops=std::max(treetops,double(t.ground+t.height+t.radius));
    int rays=0;
    double minGap=90.;
    for(bool second:{false,true})
    {
        const PassengerCar car{second};
        const auto faces=window(stock,car);
        for(bool occupied:{false,true})
        {
            if(second && occupied)continue; // same clear opposite pane
            for(const auto& interval:Views)
            for(double d=interval.begin;d<=interval.end;d+=100.)
            {
                const auto p=eye(line,d,car,occupied);
                assert(p.z>treetops && p.z>-46000. && p.z<Summit.z);
                const auto ray=Summit-p;
                const auto dir=ray*(1./ray.length());
                const Basis frame(line.coach(d,!second));
                const auto start=frame.local(p),look=frame.local(Summit)-start;
                assert(look.y>0. && look.z>0. && std::abs(start.x-(second?-805.:805.))<1.e-6);
                bool glass=false;
                for(const auto& tri:faces)
                {
                    if(!tri.hit(start,look))continue;
                    if(!tri.glass)std::cerr<<"Opaque stock at "<<d<<" B="<<second<<" seated="<<occupied<<'\n';
                    assert(tri.glass);
                    glass=true;
                }
                assert(glass);
                for(const auto& box:structures)assert(!intersects(box,p,dir));
                minGap=std::min(minGap,skyline(edges,p));
                ++rays;
            }
        }
    }
    std::cout<<"Survey rays "<<rays<<", minimum foreground gap "<<minGap<<" degrees. "<<std::flush;
    assert(minGap>5.);
    return rays;
}

void same(const Service& a,const Service& b)
{
    assert(a.target()==b.target() && a.boardedAt()==b.boardedAt() && a.way()==b.way());
    assert(a.station()==b.station() && a.arrivals()==b.arrivals() && a.phase()==b.phase());
    assert(std::abs(a.distance()-b.distance())<.001 && std::abs(a.velocity()-b.velocity())<.001);
    assert(std::abs(a.remaining()-b.remaining())<.00001 && std::abs(a.door()-b.door())<.00001);
}

int journeys(const Line& line)
{
    int segments=0;
    for(int from=0;from<NumStations;++from)
    for(int to=0;to<NumStations;++to)
    {
        if(from==to)continue;
        Service t;
        int wallet=12,active=-1;
        const int sign=to>from?1:-1;
        assert(offer(t,line,active).action==Action::None);
        assert(t.start(line) && t.waitFor(from,to,true)==Result::Accepted);
        assert(offer(t,line,active).action==Action::None);
        assert(t.board(from,to,wallet,true,true)==Result::Accepted && wallet==10);
        const auto start=t.arrivals();
        auto direct=t;
        assert(direct.skip()==Result::Accepted);
        for(int i=sign>0?0:1;i>=0 && i<Count;i+=sign)
        {
            const Section& span=Views[i];
            if(span.lower<std::min(from,to) || span.lower>=std::max(from,to))continue;
            const auto choice=offer(t,line,active);
            assert(choice.index==i && choice.action==Action::Seek);
            auto saved=t;
            for(const auto bad:{Offer{},Offer{1-i,Action::Seek},Offer{i,Action::Watch},Offer{i,Action::Return}})
            {
                assert(!apply(t,line,active,bad) && active<0);
                same(t,saved);
            }
            t.threshold(true);
            assert(!apply(t,line,active,choice) && active<0);
            t.threshold(false);
            same(t,saved);
            assert(!apply(t,{},active,choice) && active<0);
            assert(apply(t,line,active,choice) && watching(t,active));
            assert(std::abs(t.distance()-span.entry(sign))<.001);
            const int origin=span.lower+(sign<0?1:0);
            assert(t.arrivals()==start+std::abs(origin-from));
            assert(t.target()==to && t.boardedAt()==from && wallet==10);
            const auto length=std::abs(line.stop[origin+sign]-line.stop[origin]);
            const auto leg=Schedule::leg(length,line.stop.back()-line.stop.front(),sign);
            const auto offset=std::abs(span.entry(sign)-line.stop[origin])/leg.cruise+Schedule::Ramp*.5;
            // Compare with the continuous clock, including all intervening
            // opening/dwell cycles. Locate the same view from every phase.
            while(saved.station()!=origin || saved.phase()==Phase::Opening)
            {
                auto check=saved;
                int another=-1;
                assert(apply(check,line,another,choice));
                same(check,t);
                saved.advance(saved.remaining());
            }
            for(auto phase:{Phase::Open,Phase::Closing,Phase::Moving})
            {
                assert(saved.phase()==phase);
                int another=-1;
                auto check=saved;
                assert(apply(check,line,another,choice));
                same(check,t);
                saved.advance(phase==Phase::Moving?offset:saved.remaining());
            }
            same(t,saved);
            assert(!apply(t,line,active,choice));
            const auto back=offer(t,line,active);
            assert(back.action==Action::Return && apply(t,line,active,back) && active==-1);
            same(t,saved);
            const auto watch=offer(t,line,active);
            assert(watch.action==Action::Watch && !apply(t,line,active,choice));
            assert(apply(t,line,active,watch) && active==i);
            same(t,saved);
            const double seconds=(span.end-span.begin)/leg.cruise;
            assert(seconds>35. && seconds<50.);
            t.advance(seconds-1.);
            assert(watching(t,active) && offer(t,line,-1).action==Action::None);
            t.advance(1.1);
            assert(!watching(t,active) && !apply(t,line,active,back));
            active=-1;
            const auto after=t;
            assert(!apply(t,line,active,watch) && !apply(t,line,active,back));
            same(t,after);
            ++segments;
        }
        assert(offer(t,line,active).action==Action::None);
        assert(t.skip()==Result::Accepted);
        same(t,direct);
        assert(t.requestedExit() && offer(t,line,-1).action==Action::None);
        assert(t.exit(wallet,true)==Result::Accepted && wallet==10);
    }
    return segments;
}

void locked(const Line& line)
{
    Service t;
    int cash=2,active=-1;
    assert(t.start(line) && t.board(0,5,cash,true,true)==Result::Accepted);
    const auto choice=offer(t,line,active);
    t.advance(t.remaining()+.4);
    t.threshold(true);
    t.threshold(false);
    assert(t.phase()==Phase::Opening && offer(t,line,active).action==Action::None);
    assert(!apply(t,line,active,choice) && active==-1);
    t.advance(t.remaining());
    assert(apply(t,line,active,choice));
    assert(t.nextCall()==Result::Accepted && !watching(t,active));
    assert(t.station()==3 && t.target()==5 && t.arrivals()==3 && cash==0);
    assert(t.exit(cash,true)==Result::Accepted && cash==0 && !watching(t,active));
}

}

int main(int argc,char** argv)
{
    if(argc!=2)return 2;
    const auto line=EBMRailData::makeLine();
    assert(line.ready);
    const int count=geometry(line,argv[1]);
    assert(count>1200);
    locked(line);
    const int segments=journeys(line);
    assert(segments==34);
    std::cout<<"PASS 30 journeys, "<<segments<<" viewing opportunities across both directions.\n";
}
