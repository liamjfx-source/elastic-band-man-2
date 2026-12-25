// Poses for the detailed Bhe 4/6. UE centimetres, X uphill, Y platform,
// Z up. Independent of the engine so the complete route can be swept on CPU.
#pragma once
#include "AlpineRun.h"

namespace EBMRailMotion
{
using EBMAlpine::DegPerRad;
using EBMAlpine::Line;
using EBMAlpine::Orientation;
using EBMAlpine::Position;

inline constexpr double AxleHeight=35.3077490736439;
inline constexpr double PitchRadius=30.5577490736439;
inline constexpr double RackPitch=12.;
inline constexpr int Trucks=7,Wheels=10,Pinions=16,Poles=21,Parts=27;
inline constexpr int PinionAxle[]={0,1,2,3,4};
inline constexpr double TruckCentre[]={1315.,-1315.,0.};
inline constexpr double ShoeX[]={1255.,275.,-1255.};
inline constexpr double AxleX(int i) {return TruckCentre[i/2]+(i%2==0 ? -90.:90.);}
inline double dot(Position a,Position b){return a.x*b.x+a.y*b.y+a.z*b.z;}

struct Basis
{
    Position point,forward,right,up;
    explicit Basis(Orientation pose):point(pose.point)
    {
        const double c=std::cos(pose.yaw/DegPerRad),s=std::sin(pose.yaw/DegPerRad);
        const double cp=std::cos(pose.pitch/DegPerRad),sp=std::sin(pose.pitch/DegPerRad);
        forward={cp*c,cp*s,sp};
        right={-s,c,0.};
        up={-sp*c,-sp*s,cp};
    }
    Position local(Position world) const
    {
        const auto v=world-point;
        return {dot(forward,v),dot(right,v),dot(up,v)};
    }
    Position world(Position p) const{return point+forward*p.x+right*p.y+up*p.z;}
};

inline Orientation tangent(const Line& line,double d,double halfSpan)
{
    return Orientation::from(line.at(d),line.at(d+halfSpan)-line.at(d-halfSpan));
}

// The wires, bars and rails use the same mitred, horizontally offset joins
// as RailInfrastructure.h. Precompute the offsets once, not per wheel.
struct Guide
{
    std::vector<Position> rights;
    bool fit(const Line& line)
    {
        rights.clear();
        if (!line.ready || line.arc.size()<2) return false;
        Position previous;
        for(std::size_t i=1;i<line.vertices.size();++i)
        {
            const auto delta=line.vertices[i]-line.vertices[i-1];
            const double inv=1./std::hypot(delta.x,delta.y);
            const Position r={-delta.y*inv,delta.x*inv,0.};
            rights.push_back(i==1 ? r : (r+previous)*(1./(std::max)(1.,1.+dot(r,previous))));
            previous=r;
        }
        rights.push_back(previous);
        return true;
    }
    Position offset(const Line& line,double d,double y,double height) const
    {
        if (!line.ready || rights.size()!=line.arc.size() || !std::isfinite(d)) return {};
        const auto found=std::upper_bound(line.arc.begin(),line.arc.end(),d);
        const std::size_t k=std::clamp<std::size_t>(static_cast<std::size_t>(found-line.arc.begin()),1,line.arc.size()-1);
        const double t=std::clamp((d-line.arc[k-1])/(line.arc[k]-line.arc[k-1]),0.,1.);
        const auto a=line.vertices[k-1]+rights[k-1]*y,b=line.vertices[k]+rights[k]*y;
        return a+(b-a)*t+Position{0.,0.,height};
    }
    // Solve for the point on the wire in the body's collector plane.
    Position contact(const Line& line,const Basis& car,double d,double x,double y) const
    {
        double s=d+x-car.forward.z*480.;
        Position p;
        for(int j=0;j<5;++j)
        {
            p=car.local(offset(line,s,y,480.));
            s+=x-p.x;
        }
        return p;
    }
};

struct Transform
{
    Orientation pose;
    double pitchLocal=0.,heightScale=1.,wireLateral=0.;
};

struct Rig
{
    std::array<Transform,Parts> parts{};
    bool set(const Line& line,const Guide& guide,double d,double opening)
    {
        if(!line.ready || guide.rights.size()!=line.arc.size() ||
           !std::isfinite(d) || !std::isfinite(opening) ||
           d<line.stop.front() || d>line.stop.back() || opening<0. || opening>1.) return false;
        parts[0].pose=line.coach(d,true);
        parts[1].pose=line.coach(d,false);
        parts[6].pose=line.centre(d);
        for(int i=2;i<6;++i)
        {
            auto& a=parts[i].pose;
            a=parts[i<4?0:1].pose;
            a.point=Basis(a).world({(i%2?90.:-90.)*opening,0.,0.});
        }
        for(int j=0;j<3;++j)
            parts[Trucks+j].pose=tangent(line,d+TruckCentre[j],90.);
        // The wheel and rack plate spin coaxially, at different angular
        // velocities. Absolute chainage gives a continuous reversal, including
        // after skips. A positive forward roll is negative pitch in Unreal.
        const double travelled=d-line.stop.front();
        for(int i=0;i<6;++i)
        {
            auto& wheel=parts[Wheels+i];
            wheel.pose=parts[Trucks+i/2].pose;
            wheel.pose.point=line.at(d+AxleX(i))+Basis(wheel.pose).up*AxleHeight;
            wheel.pitchLocal=-std::remainder(travelled/AxleHeight*DegPerRad,360.);
        }
        for(int i=0;i<5;++i)
        {
            auto& pinion=parts[Pinions+i];
            pinion.pose=parts[Wheels+PinionAxle[i]].pose;
            pinion.pitchLocal=-std::remainder(travelled/PitchRadius*DegPerRad,360.);
        }
        for(int i=0;i<6;++i)
        {
            auto& arm=parts[Poles+i];
            arm.pose=parts[i<4?0:1].pose;
            const Basis car(arm.pose);
            const double x=ShoeX[i/2],y=i%2 ? 42.:-42.;
            const auto top=guide.contact(line,car,d,x,y);
            if (std::abs(top.x-x)>.02 || top.z<440. || top.z>510. || std::abs(top.y-y)>23.) return false;
            arm.pose.point=car.world({x,y,350.});
            // Contact may slide across the 48 cm wide carbon strip. Keep
            // the collector base flat on the roof through tight curves.
            arm.wireLateral=top.y-y;
            arm.heightScale=(top.z-350.)/130.;
        }
        return true;
    }
};

// +Y in the Blender fixture becomes -Y in the game. Rack 0 crests are
// aligned to chainage zero at the first platform. The second is half a
// pitch ahead. Cells are independent of train speed and update in metre bins.
struct RackTooth
{
    Position centre;
    double yaw=0.,pitch=0.;
};
inline std::vector<RackTooth> teeth(const Line& line,const Guide& guide,double centre,double radius)
{
    std::vector<RackTooth> result;
    if (!line.ready || guide.rights.size()!=line.arc.size() || !std::isfinite(centre) ||
        !std::isfinite(radius) || centre<0. || centre>line.arc.back() || radius<1. || radius>25000.) return result;
    const double lo=(std::max)(5.,centre-radius),hi=(std::min)(line.arc.back()-5.,centre+radius);
    const double origin=line.stop.front();
    const int first=static_cast<int>(std::floor((lo-origin)/RackPitch));
    const int last=static_cast<int>(std::ceil((hi-origin)/RackPitch));
    for (int k=first;k<=last;++k)
    for(int side=0;side<2;++side)
    {
        const double d=origin+k*RackPitch+side*RackPitch*.5;
        if(d<lo || d>hi) continue;
        const auto pose=tangent(line,d,4.2);
        const double y=side==0 ? -2.8:2.8;
        result.push_back({guide.offset(line,d,y,4.60),pose.yaw,pose.pitch});
    }
    return result;
}
} // namespace EBMRailMotion
