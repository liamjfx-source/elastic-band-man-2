#pragma once
// End-of-track hardware in the existing terminal clearances. Centimetres.
// Positive X points away from the service on both ends. The rack, rails
// and chassis rotate together. The catenary mast stays vertical.
#include "RailEntrance.h"

namespace EBMRailEnds
{
using EBMAlpine::Line;
using EBMAlpine::Position;
using EBMAlpine::Orientation;
using EBMRailMotion::Basis;
using EBMRailEntrance::Paint;
constexpr double Setback=340.,Coupling=43.4,PostOffset=206.;

enum class Role { Shoe, Steelwork, Contact, Board, RedLight, Foot, Mast, Hanger, Clamp };
struct Part
{
    Role role;
    Paint paint;
    Orientation pose;
    Position size;
    bool solid;
};

inline bool alignment(const Line& line,int stop,Orientation& end)
{
    if(!line.ready || (stop!=0 && stop!=EBMAlpine::NumStations-1) ||
       line.vertices.size()<2 || line.arc.size()!=line.vertices.size())return false;
    const bool first=stop==0;
    const auto last=line.vertices.size()-1;
    const auto point=line.vertices[first?0:last];
    const auto outward=point-line.vertices[first?1:last-1];
    const double spare=first?line.stop.front():line.arc.back()-line.stop.back();
    if(!point.finite() || !outward.finite() || !std::isfinite(spare) ||
       spare<2800. || outward.length()<Setback+48.)return false;
    end=Orientation::from(point,outward);
    return true;
}

template<class Draw> bool build(const Line& line,int stop,Draw draw)
{
    Orientation outer;
    if(!alignment(line,stop,outer))return false;
    const Basis local(outer);
    const auto part=[&](Role role,Paint paint,double x,double y,double z,double a,double b,double c,
                        bool solid=false,double tilt=0.)
    {
        const auto p=local.world({x-Setback,y,z});
        draw(Part{role,paint,{p,outer.yaw,outer.pitch+tilt},{a,b,c},solid});
    };
    for(double side:{-1.,1.})
    {
        // Rail saddles at the gauge centres, outside both rack bars.
        const double y=53.*side;
        part(Role::Shoe,Paint::Steel,134.,y,5.,260.,19.,10.,true);
        part(Role::Steelwork,Paint::Zinc,134.,y,11.,253.,16.,2.);
        part(Role::Steelwork,Paint::Red,39.,y,32.,20.,15.,40.,true);
        const double dx=181.,dz=37.;
        part(Role::Steelwork,Paint::Steel,49.+dx*.5,y,50.-dz*.5,std::hypot(dx,dz),12.,11.,
             true,-std::atan2(dz,dx)*EBMAlpine::DegPerRad);
        for(double x:{18.,62.,194.,246.})
            for(double rim:{-1.,1.})
                part(Role::Steelwork,Paint::Zinc,x,y+rim*9.8,5.,10.,2.,6.);
        part(Role::Steelwork,Paint::Red,235.,y,15.,30.,18.,6.);
        part(Role::Board,Paint::Steel,27.,side*26.,86.7,8.,8.,54.6,true);
    }
    // Flat elastomer face centred on the operating POLARIS coupling,
    // with clearance below it for the Abt rack. No change to braking.
    part(Role::Steelwork,Paint::Red,18.,0.,Coupling,22.,185.,32.,true);
    part(Role::Contact,Paint::Night,-2.,0.,Coupling,18.,62.,28.,true);
    for(double side:{-1.,1.})
    {
        part(Role::Steelwork,Paint::Chalk,6.3,side*64.,Coupling,1.4,35.,31.);
        part(Role::Steelwork,Paint::Zinc,5.,side*85.,Coupling,4.,7.,23.);
        part(Role::Steelwork,Paint::Steel,-11.9,side*23.,Coupling,1.8,7.,22.);
    }
    // A high contrast stop board with two steady red end markers.
    part(Role::Board,Paint::Steel,27.,0.,144.,12.,124.,60.,true);
    part(Role::Board,Paint::Chalk,20.,0.,144.,2.,120.,56.);
    part(Role::Board,Paint::Red,18.5,0.,144.,1.,113.,19.);
    part(Role::Board,Paint::Zinc,24.,0.,176.,23.,130.,4.);
    if(stop!=0)part(Role::Board,Paint::Snow,24.,0.,180.,21.,126.,4.);
    for(double side:{-1.,1.})
    {
        part(Role::Board,Paint::Night,16.,side*40.,144.,4.,25.,25.);
        part(Role::RedLight,Paint::EndRed,13.,side*40.,144.,2.,17.,17.);
        part(Role::Board,Paint::Steel,11.,side*40.,158.,14.,28.,3.);
    }
    const double pole=stop==0?PostOffset:-PostOffset;
    const Basis plumb({outer.point,outer.yaw,0.});
    const auto upright=[&](Role role,Paint tint,double y,double lo,double hi,double length,double width,bool solid)
    {
        draw(Part{role,tint,{plumb.world({0.,y,(lo+hi)*.5}),outer.yaw,0.},
                  {length,width,hi-lo},solid});
    };
    upright(Role::Foot,Paint::Steel,pole,-86.,29.,44.,44.,true);
    upright(Role::Mast,Paint::Zinc,pole,29.,556.,15.,15.,true);
    upright(Role::Mast,Paint::Steel,pole*.29,521.,533.,16.,310.,true);
    for(double side:{-1.,1.})
    {
        upright(Role::Hanger,Paint::Zinc,42.*side,498.,522.,5.,5.,false);
        upright(Role::Clamp,Paint::Night,42.*side,480.,499.,9.,9.,false);
    }
    return true;
}
} // namespace EBMRailEnds
