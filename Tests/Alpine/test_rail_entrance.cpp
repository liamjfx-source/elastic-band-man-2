#include "RailEntrance.h"
#include "RailData.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace EBMRailEntrance;
using EBMRailMotion::Basis;
int pieces=0,checks=0,supports=0;

bool overlap(const Part& a,const Part& b,double margin)
{
    return std::abs(a.x-b.x)<(a.length+b.length)*.5+margin &&
           std::abs(a.y-b.y)<(a.width+b.width)*.5+margin &&
           std::abs(a.z-b.z)<(a.height+b.height)*.5+margin;
}

void validate(int index,const Orientation& pose,const std::vector<EBMInfra::Box>& civil)
{
    std::vector<Part> signs;
    build(pose,index,[&](Part p){signs.push_back(p);});
    const Basis local({mount(pose,0.,0.,0.),pose.yaw,0.});
    int shoes=0;
    for(std::size_t k=0;k<signs.size();++k)
    {
        const auto& part=signs[k];
        const Position centre=mount(pose,part.x,part.y,part.z);
        const Position delta{part.x,part.y,part.z};
        assert((local.local(centre)-delta).length()<1.e-6 && centre.finite());
        assert(part.length>.1 && part.width>.1 && part.height>.1);
        assert(part.y-part.width*.5>610. && part.y+part.width*.5<Ramp::Top);
        const double edge=std::abs(part.x)+part.length*.5;
        assert(edge<220.);
        const double dz=part.z-.5*part.height;
        const double dx=std::abs(part.x)-part.length*.5;
        if(dx<150.)assert(dz>240.+edge*std::abs(std::tan(pose.pitch/DegPerRad)));
        // No unsupported plates, trim, light strips, decals or icons.
        bool touches=false;
        for(std::size_t j=0;j<k;++j)
        {
            assert(!overlap(part,signs[j],-.0001));
            if(overlap(part,signs[j],.0001))touches=true;
            ++checks;
        }
        if(!touches)
        {
            assert(part.solid && part.z<50. && dx>160.);
            for(double x:{part.x-part.length*.5,part.x+part.length*.5})
            {
                const double drop=x*std::tan(pose.pitch/DegPerRad)-dz;
                assert(drop>0. && drop<5.);
            }
            ++shoes;
        }
        else ++supports;
        if(part.solid)
        {
            for(double x:{-50.,0.,50.})
            {
                const Part sweep{Paint::Red,x,Side,105.,88.,160.,210.,true};
                assert(!overlap(part,sweep,0.));
            }
        }
        ++pieces;
    }
    assert(shoes==2);
    for(int face:{-1,1})
    {
        for(double z:{Title,Detail})
        {
            const double h=z==Title?37.:21.;
            const Part type{Paint::Chalk,face*TypeX,Side+face*(TextFace-Side),z,TypeWidth,.4,h};
            assert(type.x*face-TypeWidth*.5> -SignalX+43.5 && type.x*face+TypeWidth*.5<203.);
            assert(z-h*.5>276. && z+h*.5<372.);
            for(const auto& item:signs)assert(!overlap(type,item,0.));
        }
    }
    // Existing supports and shelter stop either side. Project the half
    // extents of the actual boxes onto the level frame around the gate.
    for(const auto& b:civil)
    {
        const Position centre=local.local({b.x,b.y,b.z});
        if(centre.length()>2800.)continue;
        Basis axis({{},b.yaw,b.pitch});
        const double roll=b.roll/DegPerRad;
        const auto y=axis.right*std::cos(roll)-axis.up*std::sin(roll);
        const auto z=axis.right*std::sin(roll)+axis.up*std::cos(roll);
        const auto span=[&](Position a)
        {
            using EBMRailMotion::dot;
            return std::abs(dot(a,axis.forward))*b.length+std::abs(dot(a,y))*b.width+
                   std::abs(dot(a,z))*b.height;
        };
        const Part bounds{Paint::Red,centre.x,centre.y,centre.z,span(local.forward),
                          span(local.right),span(local.up)};
        if(EBMInfra::walkable(b) || (b.finish==EBMInfra::Finish::Wall && b.length==4180.))continue;
        for(const auto& item:signs)assert(!overlap(bounds,item,-.01));
    }
}

} // namespace

int main()
{
    const auto track=EBMRailData::makeLine();
    const auto civil=EBMRailData::buildStructures();
    const int metres[]={1605,1771,2213,2583,2816,3089};
    int panes=0;
    for(const auto& b:civil)
        if(b.finish==EBMInfra::Finish::Glass && b.height>60.)
        {
            assert(EBMInfra::blocksWalker(b) && b.width==5. && b.height==222.);
            ++panes;
        }
    assert(track.ready && panes==20);
    std::set<std::uint32_t> swatches{std::begin(Tints),std::end(Tints)};
    assert(swatches.size()==std::size(Tints) && !swatches.count(Glazing));
    for(int s=0;s<EBMAlpine::NumStations;++s)
    {
        const auto stop=track.station(s);
        assert(elevation(stop)==metres[s]);
        validate(s,stop,civil);
    }
    assert(supports+12==pieces);
    std::printf("PASS six station entrances, %d pieces, %d contacts and %d pair checks, %d tall shelter panes.\n",
        pieces,supports,checks,panes);
}
