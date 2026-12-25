#pragma once
#include "RailPlatforms.h"

// Test-only feedback for real character movement along one station. The
// controller produces an input vector and never sets the player's location.
namespace R48Deck
{
using namespace EBMRailPlatforms;
constexpr int Last=NumStations-1;
constexpr int target(int station){return station==Last ? 0 : station+1;}
constexpr int cash(int step){return (NumStations-step)*Service::Ticket;}
constexpr int calls(int step){return step==NumStations ? Last*2:step;}
constexpr Position picture(int stop)
{
    // Look out of the unmarked gap between A and B, with a slight lateral
    // offset so a third-person character does not eclipse the hanging sign.
    return {platformCentre(stop)+125.,312.,0.};
}
struct Observation
{
    Position feet;
    double speed;
    bool walking;
    int active;
};

// Optional ramp extension to the ordinary A → gap → B test. Observation.z
// is always measured from the *upper* platform tangent, including at the
// lower landing. The live character supplies every foot position.
enum class Leg { Out, Descend, Outside, Ascend, Back, Complete, Failed };
struct Excursion
{
    using Ramp=EBMInfra::Ramp;
    static constexpr double Landing=Ramp::Bottom+180.;
    Leg leg=Leg::Out;
    Position previous{},input{};
    int steps=0;
    double distance=0.,active=0.,rest=0.,peak=0.;
    bool down=false,up=false;

    bool resume()
    {
        if(leg!=Leg::Outside || !down)return false;
        leg=Leg::Ascend;
        rest=0.;
        return true;
    }
    Leg update(int stop,const Observation& seen,double dt)
    {
        input={};
        const Position p=seen.feet;
        if(leg==Leg::Complete || leg==Leg::Failed || stop<0 || stop>Last || !seen.walking ||
           !p.finite() || !std::isfinite(seen.speed) || seen.speed<0. || seen.speed>535. ||
           !std::isfinite(dt) || dt<=0. || dt>.5 || (seen.active!=-1 && seen.active!=stop) ||
           (seen.active==stop)!=eligible(p.x,p.y,p.z))
            return leg=Leg::Failed;
        const bool across=leg==Leg::Out || leg==Leg::Back;
        const double error=std::abs(p.z+58.-Ramp::surface(p.y));
        if(error>9. || p.y<Waiting-26. || p.y>Landing+26. ||
           (across && (std::abs(p.y-Waiting)>26. || p.x<Door-26. || p.x>Ramp::Centre+26.)) ||
           (!across && std::abs(p.x-Ramp::Centre)>26.))return leg=Leg::Failed;
        if(!steps)
        {
            if(std::hypot(p.x-Door,p.y-Waiting)>16. || seen.speed>8. || seen.active!=stop)
                return leg=Leg::Failed;
            previous=p;
        }
        const double shift=std::hypot(p.x-previous.x,p.y-previous.y);
        if(shift>dt*535.+2. || std::abs(p.z-previous.z)>shift*.13+7.)
            return leg=Leg::Failed;
        peak=std::max(peak,error);
        previous=p;
        distance+=shift;
        active+=dt;
        if(++steps>100000 || active>78. || distance>5020.)return leg=Leg::Failed;
        if(leg==Leg::Outside)
        {
            if(std::abs(p.y-Landing)>10. || seen.active!=-1 || seen.speed>5.)return leg=Leg::Failed;
            return leg;
        }
        if(std::abs(p.y-Ramp::Middle)<145.)
        {
            if(leg==Leg::Descend)down=true;
            if(leg==Leg::Ascend)up=true;
        }
        const double x=(leg==Leg::Back ? Door:Ramp::Centre)-p.x;
        const double y=(leg==Leg::Descend ? Landing:Waiting)-p.y;
        const double range=std::hypot(x,y);
        if(range<=8. && seen.speed<=5.)
        {
            rest+=dt;
            if(rest>=.15)
            {
                rest=0.;
                if(leg==Leg::Out)leg=Leg::Descend;
                else if(leg==Leg::Descend && down && seen.active==-1 && distance>=2390. &&
                        distance<=2510.)leg=Leg::Outside;
                else if(leg==Leg::Ascend && up && seen.active==-1)leg=Leg::Back;
                else if(leg==Leg::Back && down && up && distance>=4780. &&
                        seen.active==stop && steps>=30)leg=Leg::Complete;
                else leg=Leg::Failed;
                return leg;
            }
        }
        else rest=0.;
        if(range>6.)
        {
            const double strength=std::min(.65,range*.009);
            input={x*strength/range,y*strength/range,0.};
        }
        return leg;
    }
};

enum class Stage { Start, ToBoard, AtBoard, ToDoor, AtDoor, Failed };
struct Crossing
{
    Position previous{},input{};
    double distance=0.,timer=0.,rest=0.;
    int steps=0;
    Stage state=Stage::Start;
    bool gap=false,fromB=false;
    bool begin(int stop,const Observation& at,bool reverse=false)
    {
        if(state!=Stage::Start || stop<0 || stop>Last || !at.walking ||
           at.active!=stop || !at.feet.finite() || !std::isfinite(at.speed) ||
           std::abs(at.feet.x-(reverse?-Door:Door))>12. || std::abs(at.feet.y-Waiting)>12. ||
           std::abs(at.feet.z)>6. || at.speed<0. || at.speed>8.)return false;
        previous=at.feet;
        fromB=reverse;
        state=Stage::ToBoard;
        return true;
    }
    bool resume()
    {
        if(state!=Stage::AtBoard || !gap)return false;
        state=Stage::ToDoor;
        rest=timer=0.;
        return true;
    }
    Stage update(int stop,const Observation& at,double dt)
    {
        input={};
        if((state!=Stage::ToBoard && state!=Stage::ToDoor) || stop<0 || stop>Last ||
           !at.walking || !at.feet.finite() || !std::isfinite(at.speed) ||
           !std::isfinite(dt) || dt<=0. || dt>.5 || at.speed<0. || at.speed>500. ||
           std::abs(at.feet.z)>8. || std::abs(at.feet.x)>520. || at.feet.y<266. || at.feet.y>410.)
            return state=Stage::Failed;
        timer+=dt;
        const double step=std::hypot(at.feet.x-previous.x,at.feet.y-previous.y);
        if(step>dt*500.+2. || timer>14. || (at.active!=-1 && at.active!=stop) ||
           (at.active==stop)!=eligible(at.feet.x,at.feet.y,at.feet.z))return state=Stage::Failed;
        previous=at.feet;
        distance+=step;
        ++steps;
        const bool first=state==Stage::ToBoard;
        const auto aim=first?picture(stop):Position{fromB?Door:-Door,Waiting,0.};
        const double x=aim.x-at.feet.x,y=aim.y-at.feet.y;
        const double range=std::hypot(x,y);
        if(range<=8. && at.speed<=5.)
        {
            rest+=dt;
            if(rest>=.14)
            {
                if(first)
                {
                    if(at.active!=-1 || std::abs(at.feet.x)>200.)return state=Stage::Failed;
                    gap=true;
                    return state=Stage::AtBoard;
                }
                if(!gap || at.active!=stop || distance<944. || distance>1100. || steps<10)
                    return state=Stage::Failed;
                return state=Stage::AtDoor;
            }
        }
        else rest=0.;
        if(range>6.)
        {
            const double strength=std::min(.52,range*.009);
            input={x*strength/range,y*strength/range,0.};
        }
        return state;
    }
};
}
