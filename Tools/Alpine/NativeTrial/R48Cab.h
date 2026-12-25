#pragma once
// POLARIS 3091 cab dimensions in the reviewed, mirrored Unreal frames.
// Colour identifiers are from the immutable interchange model.
#include "R48Lighting.h"

namespace R48Cab
{
constexpr std::uint32_t White=0xfff7dfu,Red=0x921b19u,Lens=0xcce4ecu;
constexpr int AdditionalInstances=2;
constexpr double LensX=1681.5,LensY=109.1,LensZ=71.2;
constexpr double AimDown=3.25,Inner=6.5,Outer=15.,Reach=3350.;
constexpr double TextX=1679.8;
constexpr bool emitter(std::uint32_t part,std::uint32_t paint,std::uint32_t kind)
{
    return part<2 && ((paint==White && kind==2) || (paint==Red && kind==0));
}
constexpr bool cover(std::uint32_t part,std::uint32_t paint,std::uint32_t kind)
{
    return part<2 && paint==Lens && kind==0;
}
constexpr std::uint32_t material(std::uint32_t part,std::uint32_t paint,std::uint32_t kind,bool enabled)
{
    const auto ordinary=paint|(kind<<24);
    return enabled && part==1 && emitter(part,paint,kind) ? ordinary|0x80000000u : ordinary;
}
constexpr int sign(int end){return end==0?1:-1;}
constexpr bool leading(int end,int way){return end>=0 && end<2 && sign(end)==way;}

struct State
{
    double Beam=0.;
    float WhiteGlow=0.f,RedGlow=0.f;
};
inline State power(const EBMRailLamps::Lighting& tunnel,double d,int way,int end)
{
    if((way!=1 && way!=-1) || end<0 || end>1 || !std::isfinite(d))return {};
    if(!leading(end,way))return {0.,0.f,3.6f};
    // Let the optical beam meet a portal before the train itself.
    // Blend three samples along the forward throw in either direction.
    const double start=d+way*LensX;
    const double mix=.30*tunnel.cover(start)+.45*tunnel.cover(start+way*900.)+
                     .25*tunnel.cover(start+way*1920.);
    return {32.+488.*mix,2.5f,0.f};
}
constexpr EBMAlpine::Position eye(int way)
{
    return {1563.*way,-36.*way,238.};
}
// A windscreen can flare when both headlights and the glazing are in
// view. Fade in a cab-only grade over the portals, with a short look ahead.
// Use the actual viewing end even during the stop before passengers leave.
constexpr float CabEv=-.70f,CabBloom=.12f,CabContrast=1.095f;
inline double treatment(const EBMRailLamps::Lighting& tunnel,double d,int way)
{
    if((way!=1 && way!=-1) || !std::isfinite(d))return 0.;
    const double windscreen=d+eye(way).x;
    return .65*tunnel.cover(windscreen)+.25*tunnel.cover(windscreen+way*600.)+
           .10*tunnel.cover(windscreen+way*1300.);
}
constexpr double yaw(double pan)
{
    return std::clamp(pan*.5,-12.,16.);
}
constexpr double pitch(double tilt)
{
    return std::clamp(-5.+tilt*.60,-12.,10.);
}
}
