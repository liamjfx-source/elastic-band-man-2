// Does not measure the final image. Check the geometric and photometric inputs.
#include "R48Lighting.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace EBMRailLamps;
void require(bool value,const char* reason)
{
    if (!value) {std::fprintf(stderr,"Lighting failed: %s\n",reason);std::exit(1);}
}

void lampPositions()
{
    for (int i=0;i<Count;++i)
    {
        const int twin=(i+Count/2)%Count;
        require(frame(twin)!=frame(i) && along(twin)==-along(i),"mirror pair");
        // The surveyed body has eight 169 cm diffusers on each side at
        // 302.8 cm, the first begins at 43.5 cm and the pitch is 176.4 cm.
        const double local=std::fmod(std::abs(along(i))-43.5,176.4);
        require(local>3. && local<166. && Height+3.<302.8,"source below a pair of strips");
        require(bay(i).daytime>0. && bay(i).daytime<=4. &&
                bay(i).covered==bay(i).daytime*2.,"fill limits");
    }
    // Every centre-aisle floor point must lie in at least one downward
    // cone, with a margin for the inter-car transition and door ramps.
    double peak=0.;
    for (int x=-1460;x<=1460;++x)
    {
        double nearest=9999.;
        for (int i=0;i<Count;++i) nearest=std::min(nearest,std::abs(x-along(i)));
        const double angle=std::atan2(nearest,Height-82.)*EBMAlpine::DegPerRad;
        require(angle<Outer && std::hypot(nearest,Height-58.)<Radius,"aisle falloff range");
        peak=std::max(peak,angle);
    }
    require(glow(0xfff2d8)<.6f && glow(0xffedca)<.35f &&
            glow(0xfff7df)==2.1f && glow(0x254757)<.4f,"finish selection");
    std::printf("2921 aisle samples, max angle %.2f degrees\n",peak);
}
}

int main()
{
    const auto track=EBMRailData::makeLine();
    Lighting lights;
    require(!lights.fit({}),"uninitialised route");
    auto truncated=track;
    truncated.arc.pop_back();
    require(!lights.fit(truncated),"truncated route");
    require(lights.fit(track) && lights.covers.size()==5,"five covered stretches");
    require(lights.candela(-1,0.)==0. && lights.candela(Count,0.)==0. &&
            lights.candela(0,std::numeric_limits<double>::quiet_NaN())==0.,"invalid frame");
    lampPositions();
    for (const auto span:lights.covers)
    {
        require(span.end-span.start>HalfRamp*2.,"full cover");
        for (double d:{span.start,span.end}) require(lights.cover(d)==.5,"portal midpoint");
        require(lights.cover(span.start-HalfRamp)==0. && lights.cover(span.start+HalfRamp)==1. &&
                lights.cover(span.end-HalfRamp)==1. && lights.cover(span.end+HalfRamp)==0.,
                "ramp endpoints");
        for (int i=0;i<Count;++i)
        {
            const double middle=(span.start+span.end)*.5-along(i);
            require(lights.candela(i,middle)==bay(i).covered,"skip into cover");
            for (const double stop:track.stop)
                require(lights.candela(i,stop)==bay(i).daytime,"skip or restore at station");
        }
    }
    int completed=0;
    for (int dir:{-1,1})
    for (int i=0;i<Count;++i)
    {
        const double from=dir==1?track.stop.front():track.stop.back();
        double last=lights.candela(i,from);
        int entrances=0,exits=0;
        for (double d=0.;d<track.stop.back()-track.stop.front();d+=10.)
        {
            const double at=from+dir*d;
            const auto value=lights.candela(i,at);
            require(value>=bay(i).daytime && value<=bay(i).covered,"level outside range");
            require(std::abs(value-last)<.055,"change over 10 cm");
            if (last==bay(i).daytime && value>last) ++entrances;
            if (last>value && value==bay(i).daytime) ++exits;
            last=value;
        }
        require(entrances==5 && exits==5,"bidirectional portal count");
        completed+=entrances+exits;
    }
    std::printf("R48 lighting passed, %d individual fades across five covered stretches and eight lamps\n",completed);
}
