// The private game character has world-fall guards. Keep the isolated
// railway above that boundary with one rigid root transform. The real
// survey, its heights, chainages and ordinary standalone stay untouched.
#pragma once
#include <algorithm>
#include <cmath>

namespace EBMRailEntry
{
inline constexpr double DatumCm=280000.;
inline constexpr double platformGap=2.15;
inline constexpr double height(bool privateEntry){return privateEntry?DatumCm:0.;}
inline constexpr double spawn(double deck,double half,bool privateEntry)
{
    return height(privateEntry)+deck+(privateEntry?half+platformGap:110.);
}

enum class Status { Pending, Ready, Failed };
struct Evidence
{
    bool placed,controller,platform,walking,collision,support,camera,character;
    bool complete() const
    {
        return placed && controller && platform && walking && collision && support && camera && character;
    }
};

struct Gate
{
    bool placed=false;
    Status state=Status::Pending;
    double elapsed=0.;
    int stable=0;

    bool canPlace()const {return state==Status::Pending && !placed;}
    Status sample(double dt,const Evidence& actual)
    {
        if(state!=Status::Pending || !std::isfinite(dt) || dt<=0.)return state;
        // A shader warm-up hitch must not consume the whole arrival window.
        elapsed+=std::min(dt,.25);
        if(placed && actual.complete())++stable;else stable=0;
        if(stable>=3)state=Status::Ready;
        else if(elapsed>=8.)state=Status::Failed;
        return state;
    }
};
} // namespace EBMRailEntry
