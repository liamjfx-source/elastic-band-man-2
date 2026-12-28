// Original POLARIS trial lighting. Coach-local cm, candela and degrees.
// Position-driven rather than timer-driven so reversals and skip are stable.
#pragma once
#include "RailData.h"

namespace EBMRailLamps
{
struct Lamp
{
    double station;
    double daytime;
    double covered;
};

inline constexpr int Count=8;
inline constexpr Lamp Bays[Count/2]={
    {165.,3.2,6.4}, {485.,4.,8.}, {850.,3.2,6.4}, {1240.,3.2,6.4}
};
constexpr double Height=299., Inner=41., Outer=64., Radius=332.;
constexpr double HalfRamp=550.;
inline constexpr const Lamp& bay(int i) {return Bays[i%(Count/2)];}
inline constexpr int frame(int i) {return i/(Count/2);}
inline constexpr double along(int i) {return bay(i).station*(frame(i)==0?1.:-1.);}

// Only the physical diffuser colours are reduced. Headlight lenses, cab
// displays, and the train's exterior finish use independent multipliers.
inline constexpr float glow(std::uint32_t paint)
{
    switch (paint)
    {
        case 0xfff2d8: return .58f;
        case 0xffedca: return .32f;
        case 0x254757: return .36f;
        case 0x79cdbb: return .82f;
        default: return 2.1f;
    }
}

struct Span {double start,end;};
struct Lighting
{
    std::vector<Span> covers;
    bool fit(const EBMAlpine::Line& track)
    {
        covers.clear();
        using EBMRailData::Samples;
        if (!track.ready || track.arc.size()!=std::size(Samples) ||
            Samples[0].structure==2 || Samples[track.arc.size()-1].structure==2) return false;
        double start=0.;
        for (std::size_t i=1;i<track.arc.size();++i)
        {
            if (!std::isfinite(track.arc[i]) || track.arc[i]<=track.arc[i-1]) return false;
            const bool after=Samples[i].structure==2;
            if ((Samples[i-1].structure==2)==after) continue;
            // The civil mesh places the portal halfway through each change.
            const double at=(track.arc[i-1]+track.arc[i])*.5;
            if (after) start=at;
            else covers.push_back({start,at});
        }
        return !covers.empty();
    }
    double cover(double at) const
    {
        if (!std::isfinite(at)) return 0.;
        for (const auto& span:covers)
        {
            if (at<span.start-HalfRamp) break;
            if (at>span.end+HalfRamp) continue;
            const double inset=std::min(at-span.start,span.end-at);
            const double t=std::clamp(.5+inset/(2.*HalfRamp),0.,1.);
            return t*t*(3.-2.*t);
        }
        return 0.;
    }
    double candela(int i,double train) const
    {
        if (i<0 || i>=Count || !std::isfinite(train)) return 0.;
        const auto& source=bay(i);
        return source.daytime+(source.covered-source.daytime)*cover(train+along(i));
    }
};
} // namespace EBMRailLamps
