#pragma once

// Plumb entrance and passenger information at the top of each ramp.
// Local dimensions in cm. Keep the sign level even on Rotenboden's grade.
#include "RailPlatforms.h"

namespace EBMRailEntrance
{
using EBMAlpine::Orientation;
using EBMAlpine::Position;
using EBMAlpine::DegPerRad;
using Ramp=EBMInfra::Ramp;
constexpr double Side=642.,Post=178.,Base=272.,Head=376.,TextFace=654.;
constexpr double Centre=Ramp::Centre,Title=344.,Detail=300.,TypeX=45.,TypeWidth=286.;
constexpr double SignalX=146.;
enum class Paint { Steel, Zinc, Night, Red, Chalk, Lamp, Snow, EndRed, Count };
constexpr std::uint32_t Tints[]={0x334651,0x92abb2,0x102e52,0xd3442e,0xf7f6e9,0xffedbf,0xf2f6fa,0xff2918};
static_assert(std::size(Tints)==static_cast<unsigned>(Paint::Count));
constexpr int Start=36,Glass=45;
static_assert(Start+static_cast<int>(Paint::Count)<Glass && Glass<50);
constexpr std::uint32_t Glazing=0xa2c4d2;

struct Part
{
    Paint paint;
    double x,y,z,length,width,height;
    bool solid=false;
};

inline Position mount(Orientation pose,double x,double y,double z)
{
    return pose.platform(Centre+x,y,58.+z-x*std::tan(pose.pitch/DegPerRad));
}
inline int elevation(Orientation pose)
{
    return static_cast<int>(std::round(2800.+pose.point.z*.01));
}

template<class Draw> void build(Orientation pose,int stop,Draw draw)
{
    for(double end:{-1.,1.})
    {
        const double x=Post*end;
        const double ground=x*std::tan(pose.pitch/DegPerRad);
        // Seat each shoe below its high and low corners. The narrow
        // section starts above it, all the way to the frame underside.
        const double foot=ground+21.;
        draw(Part{Paint::Steel,x,Side,ground+9.,30.,30.,24.,true});
        draw(Part{Paint::Zinc,x,Side,foot+2.,27.,27.,4.,true});
        draw(Part{Paint::Steel,x,Side,(foot+4.+Base)*.5,17.,17.,Base-foot-4.,true});
        for(double face:{-1.,1.})
            for(double line:{104.,122.})
                draw(Part{Paint::Chalk,x,Side+face*8.9,ground+line,16.,.8,4.});
    }
    // Narrow canopy with a luminous strip under the front and rear lips.
    draw(Part{Paint::Steel,0.,Side,324.,414.,18.,Head-Base,true});
    draw(Part{Paint::Zinc,0.,Side,Head+3.,424.,44.,6.,true});
    if(stop>=2)draw(Part{Paint::Snow,0.,Side,Head+9.,420.,42.,6.});
    for(double face:{-1.,1.})
    {
        const double x=-SignalX*face;
        const auto panel=[&](Paint material,double along,double depth,double high,double length,double width,double height)
        {
            draw(Part{material,along,Side+depth*face,high,length,width,height});
        };
        panel(Paint::Lamp,0.,16.,Head-1.,390.,7.,2.);
        panel(Paint::Night,0.,10.,324.,406.,2.,96.);
        panel(Paint::Red,x,11.5,324.,87.,1.,87.);
        panel(Paint::Zinc,TypeX*face,11.4,318.,285.,.8,1.);
        if(face>0.)
        {
            // Front view of a rack railcar. Each layer is supported on
            // the previous one. Keep both headlamps clear of the window.
            panel(Paint::Chalk,x,12.5,326.,47.,1.,44.);
            panel(Paint::Night,x,13.5,332.,37.,1.,20.);
            panel(Paint::Chalk,x,12.5,352.,27.,1.,5.);
            for(double side:{-1.,1.})
            {
                panel(Paint::Red,x+side*14.,13.5,314.,7.,1.,7.);
                panel(Paint::Chalk,x+side*15.,12.5,301.,7.,1.,6.);
                panel(Paint::Chalk,x+side*20.,12.5,296.,9.,1.,4.);
            }
        }
        else
        {
            // Upright exit arrow on the face seen from the platform.
            panel(Paint::Chalk,x,12.5,320.,9.,1.,47.);
            for(double side:{-1.,1.})for(int n=0;n<6;++n)
                panel(Paint::Chalk,x+side*(6.5+4.*n),12.5,341.-4.*n,4.,1.,11.);
            panel(Paint::Chalk,x,12.5,347.,9.,1.,7.);
        }
    }
}
} // namespace EBMRailEntrance
