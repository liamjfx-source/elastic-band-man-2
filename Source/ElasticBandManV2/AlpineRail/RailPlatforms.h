// Physical boarding marks, station approach and the next train visible
// from the platform. All are expressed in the measured station frame.
#pragma once
#include "RailMotion.h"
#include "RailInfrastructure.h"

namespace EBMRailPlatforms
{
using namespace EBMAlpine;
constexpr double Door=485.,Span=260.,NearEdge=225.,FarEdge=492.,Waiting=360.;
constexpr double Fascia=513.,NameZ=267.,ClockZ=238.,LetterY=426.;
constexpr double platformCentre(int stop)
{
    // Bay two is the clear bay between the paired benches.
    return (stop==0 || stop==NumStations-1)?-202.5:0.;
}
constexpr char gate(int sign){return sign>0?'A':'B';}
inline bool eligible(double x,double y,double z)
{
    return std::abs(std::abs(x)-Door)<=Span && y>=NearEdge && y<=FarEdge && std::abs(z)<=28.;
}
// The two mirrored seating bays face their respective cab ends. Select
// by the door actually used, independent of the current service direction.
// Turning the local frame by 180 degrees negates pitch on an incline.
struct PassengerCar
{
    bool second=false;
    constexpr int part() const {return second?1:0;}
    constexpr double door() const {return second?-Door:Door;}
    constexpr Position local(Position v) const {return second?Position{-v.x,-v.y,v.z}:v;}
    Orientation frame(const Line& line,double distance) const
    {
        const auto car=line.coach(distance,!second);
        return second?Orientation{car.point,car.yaw+180.,-car.pitch}:car;
    }
};

inline int boardingSide(const Line& route,int station,Position feet)
{
    if(!route.ready || !feet.finite() || station<0 || station>=NumStations)return 0;
    const auto base=route.station(station);
    const auto p=EBMRailMotion::Basis({base.point,base.yaw,0.}).local(feet);
    const double height=p.z-58.-p.x*std::tan(base.pitch/DegPerRad);
    return eligible(p.x,p.y,height) ? (p.x<0.?-1:1):0;
}

inline bool obstructs(double x,double y,double z)
{
    return y>98. && y<206. && std::abs(std::abs(x)-Door)<127. && std::abs(z)<170.;
}

enum class Aim { DoorMark, Ramp, Platform };
struct Approach
{
    int station=-1,side=0;
    Position delta{};
    double metres=0.;
    Aim aim=Aim::DoorMark;
};
inline Approach nearest(const Line& line,Position feet)
{
    Approach result;
    if(!line.ready || !feet.finite())return result;
    for(int i=0;i<NumStations;++i)
    {
        const auto pose=line.station(i);
        const auto local=EBMRailMotion::Basis({pose.point,pose.yaw,0.}).local(feet);
        // Never suggest a straight line across the track, a cliff or
        // through the back of the windbreak.
        if(std::abs(local.x)>2120. || local.y<165. || local.y>685. ||
           std::abs(local.z-58.-local.x*std::tan(pose.pitch/DegPerRad))>50.)continue;
        const int sign=local.x>=0.?1:-1;
        const auto delta=pose.platform(sign*Door,Waiting)-feet;
        return {i,sign,delta,std::hypot(delta.x,delta.y)*.01};
    }
    return result;
}

// Turn onto the centre of the ramp from the prepared landing. Wait until
// the player has cleared both handrails and the shelter before directing
// them to A. This guidance cannot grant boarding or move the player.
inline Approach guideToDoor(const Line& line,Position feet)
{
    using Flight=EBMInfra::Ramp;
    if(!line.ready || !feet.finite())return {};
    for(int i=0;i<NumStations;++i)
    {
        const auto pose=line.station(i);
        if((pose.point-feet).length()>3400.)continue;
        const auto d=EBMRailMotion::Basis({pose.point,pose.yaw,0.}).local(feet);
        if(d.y<=448. || d.y>2220.)continue;
        const double error=d.z-d.x*std::tan(pose.pitch/DegPerRad)-Flight::surface(d.y);
        if(std::abs(error)>14.)continue;
        const double lateral=std::abs(d.x-Flight::Centre);
        const bool align=d.y>=Flight::Bottom+60. && lateral>54. && d.x>=400. && d.x<=1850.;
        const bool inside=lateral<=74. || (d.y<=Flight::Top-60. && lateral<=244.);
        if(!align && !inside)continue;
        const double y=align?Flight::Bottom+160.:Waiting;
        const auto target=pose.platform(Flight::Centre,y,Flight::surface(y));
        const auto delta=target-feet;
        return {i,1,delta,std::hypot(delta.x,delta.y)*.01,align?Aim::Ramp:Aim::Platform};
    }
    return nearest(line,feet);
}

// This is a connection in a private High Ridge copy only. The lower
// landing must not become a seventh boarding zone or an unpaid exit
// from a different station. Recheck the feet at the time of a request.
enum class ReturnGate { None, Platform, Landing };
inline ReturnGate returnGate(const Line& line,Position feet,int platform,int last,
                             bool onTerrain,bool onDeck)
{
    if(!line.ready || !feet.finite() || onTerrain==onDeck)return ReturnGate::None;
    const auto zermatt=line.station(0);
    const auto d=EBMRailMotion::Basis({zermatt.point,zermatt.yaw,0.}).local(feet);
    const double height=d.z-d.x*std::tan(zermatt.pitch/DegPerRad);
    if(onDeck && platform==0 && eligible(d.x,d.y,height-58.))return ReturnGate::Platform;
    using Flight=EBMInfra::Ramp;
    if(onTerrain && platform==-1 && last==0 && std::abs(d.x-Flight::Centre)<=100. &&
       d.y>=Flight::Bottom+60. && d.y<=Flight::Bottom+320. &&
       std::abs(height-Flight::surface(d.y))<=10.)return ReturnGate::Landing;
    return ReturnGate::None;
}

enum class State { Unknown, Due, Opening, Boarding, Closing, Held, Alighting };
struct Notice
{
    int end=-1,seconds=0;
    State state=State::Unknown;
    bool operator==(const Notice& other) const
    {
        return end==other.end && seconds==other.seconds && state==other.state;
    }
};

// Project a single service only as far as its next call here. Never charge,
// reserve, clear a blocked threshold, or alter the live service for a sign.
inline Notice departure(const Service& active,int stop,bool caution)
{
    if(!active.ready() || stop<0 || stop>=NumStations)return {};
    if(caution)return {-1,0,State::Held};
    auto service=active;
    double elapsed=0.;
    for(int i=0;i<=8*NumStations;++i)
    {
        const int end=service.way()>0 ? NumStations-1:0;
        if(service.station()==stop && service.phase()!=Phase::Moving)
        {
            if(elapsed>0.)
            {
                const double opening=service.phase()==Phase::Opening?service.remaining():0.;
                return {end,static_cast<int>(std::ceil(elapsed+opening-1.e-7)),State::Due};
            }
            if(service.requestedExit())return {end,0,State::Alighting};
            if(service.held())return {end,0,State::Held};
            if(service.phase()==Phase::Closing)return {end,0,State::Closing};
            if(service.phase()==Phase::Opening)return {end,0,State::Opening};
            return {end,static_cast<int>(std::ceil(service.remaining()-1.e-7)),State::Boarding};
        }
        // There is no truthful opening time beyond a passenger's stop
        // until their safe exit succeeds, even if they are nearly there.
        if(service.held())return elapsed>0.?Notice{}:Notice{-1,0,State::Held};
        const double step=std::max(service.remaining(),1.e-8);
        service.advance(step);
        elapsed+=step;
    }
    return {};
}

enum class Paint { Frame, Screen, Enamel, Amber, White, Jade, Count };
constexpr std::uint32_t Colour[] = {0x93a7b1,0x10212b,0x114562,0xf6ab20,0xf4f6e9,0x20b9ad};
static_assert(std::size(Colour)==static_cast<unsigned>(Paint::Count));
struct Part
{
    Paint paint;
    double x,y,z,length,width,height;
};
constexpr Part Sign[]={
    {Paint::Frame,-124.,Fascia,292.,7.,7.,14.},
    {Paint::Frame, 124.,Fascia,292.,7.,7.,14.},
    {Paint::Frame,0.,Fascia,252.,320.,12.,66.},
    {Paint::Screen,0.,506.,252.,314.,2.,61.},
    {Paint::Amber,-148.,504.5,252.,6.,1.,52.},
    {Paint::Enamel,0.,504.5,253.,278.,1.,1.},
    {Paint::Jade,150.,504.5,267.,5.,1.,18.}
};
constexpr double FaceY=503.;
// Two bracketed waiting zones with a free central path for alighting.
// Layer thin, non-colliding paint on the deck and keep the safety stripe.
template<class Draw> void markings(double pitch,Draw draw)
{
    const double cp=std::cos(pitch/DegPerRad);
    for(int end:{-1,1})
    {
        const double centre=end*Door/cp;
        for(int side:{-1,1})
        {
            const double x=centre+side*218.;
            for(double y:{247.,459.})
            {
                // Dark enamel at the edge stays readable against sunlit paving.
                // Adjacent legs meet flush. Neither colour shares a top face.
                const double dy=y<300.?24.:-24.;
                draw(Part{Paint::Screen,x,y,.10,74.,14.,.20});
                draw(Part{Paint::Screen,x+side*30.,y+dy+(dy>0.?4.:-4.),.10,14.,42.,.20});
                draw(Part{Paint::White,x,y,.35,66.,6.,.30});
                draw(Part{Paint::White,x+side*30.,y+dy,.35,6.,42.,.30});
            }
            // Parallel queue marks and three painted approach stripes.
            draw(Part{Paint::Screen,centre+side*125.,350.,.10,16.,190.,.20});
            draw(Part{Paint::Jade,centre+side*125.,350.,.37,8.,182.,.34});
            for(int i=0;i<3;++i)
            {
                draw(Part{Paint::Screen,centre+side*167.,284.+16.*i,.10,59.,14.,.20});
                draw(Part{Paint::White,centre+side*167.,284.+16.*i,.35,51.,6.,.30});
            }
        }
        draw(Part{Paint::Enamel,centre,LetterY,.18,76.,66.,.36});
        draw(Part{Paint::Amber,centre,LetterY+37.,.18,76.,8.,.36});
        for(int i=-4;i<=4;++i)
            draw(Part{Paint::Amber,centre+i*23.,236.,.15,13.,8.,.30});
    }
}
} // namespace EBMRailPlatforms
