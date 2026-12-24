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
enum class Stage { Start, ToBoard, AtBoard, ToDoor, AtDoor, Failed };
struct Crossing
{
    Position previous{},input{};
    double distance=0.,timer=0.,rest=0.;
    int steps=0;
    Stage state=Stage::Start;
    bool gap=false;
    bool begin(int stop,const Observation& at)
    {
        if(state!=Stage::Start || stop<0 || stop>Last || !at.walking ||
           at.active!=stop || !at.feet.finite() || !std::isfinite(at.speed) ||
           std::abs(at.feet.x-Door)>12. || std::abs(at.feet.y-Waiting)>12. ||
           std::abs(at.feet.z)>6. || at.speed<0. || at.speed>8.)return false;
        previous=at.feet;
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
        const auto aim=first?picture(stop):Position{-Door,Waiting,0.};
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
