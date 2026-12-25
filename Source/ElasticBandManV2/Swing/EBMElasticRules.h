#pragma once
#include "EBMProgression.h"
#include <algorithm>
#include <cmath>

namespace EBMElastic {
inline constexpr double MinRope=160.0;
inline constexpr double MaxAcceleration=3400.0;
inline constexpr double MaxReleaseSpeed=2600.0;
inline double RestLength(double distance) {
    if (!std::isfinite(distance) || distance<MinRope) return 0;
    return (std::max)(MinRope,distance*0.72);
}
inline double Tension(double distance,double rest) {
    if (!std::isfinite(distance)||!std::isfinite(rest)||rest<MinRope||distance<=rest) return 0;
    return (std::min)(distance-rest,2000.0);
}
inline double Pull(double distance,double rest,double inwardSpeed,int level) {
    const double t=Tension(distance,rest);
    if(t<=0||!std::isfinite(inwardSpeed)) return 0;
    const double k=8.0+0.004*EBMProgression::ClampLevel(level);
    return std::clamp(t*k-3.6*inwardSpeed,0.0,MaxAcceleration);
}
inline double ReleaseBoost(double distance,double rest,int level) {
    const double t=Tension(distance,rest);
    return std::clamp(t*(0.70+0.0003*EBMProgression::ClampLevel(level)),0.0,1350.0);
}
inline double BounceSpeed(double charge,int level) {
    if(!std::isfinite(charge)) return 0;
    return 480.0+380.0*std::clamp(charge,0.0,1.0)
        + (std::min)(1000.0,2.0*EBMProgression::ClampLevel(level));
}
}
