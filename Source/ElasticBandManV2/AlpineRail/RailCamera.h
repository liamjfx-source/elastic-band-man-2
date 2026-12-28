// Local passenger controls. Angles are degrees, distances centimetres.
// These bounds are also exercised against the exported windows in Tests/Alpine.
#pragma once
#include "AlpineRun.h"

namespace EBMRailCamera
{
using EBMAlpine::DegPerRad;
using EBMAlpine::Position;

struct Motion
{
    double yaw=0., pitch=0., zoom=0.;
};

class Head
{
public:
    static constexpr int Chase=2, Aisle=3, Seat=4;
    // Optical centres in the leading coach frame. Only the occupied side
    // needs to clear the seated actor's head during a window pan.
    static constexpr Position window(double side,bool occupied)
    {
        return {805.,side*(occupied && side>0.?92.:57.),202.};
    }
    static constexpr Position seatEye(bool fitted=false)
    {
        // Lift the eye line over the folding armrest when the rider sits
        // deeper in the seat with both soles down.
        return fitted ? Position{795.,-91.,235.}:Position{793.,-112.,207.};
    }
    static constexpr double seatAspect=1.60;
    Position seatFocus(bool fitted=false) const
    {
        // Begin with head and boots in frame. A deliberate zoom favours
        // the face instead of progressively cropping the top of the head.
        const double height=fitted?166.5+27.5*current.zoom:168.+31.*current.zoom;
        return {790.-23.*current.zoom,54.4,height};
    }

    // Mouse deltas and wheel notches have already been integrated. Only
    // analog inputs are rates, so a wheel notch is stable at low frame rates.
    void input(int view,double dx,double dy,double wheel,double stickX,double stickY,
               double trigger,double dt)
    {
        if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(wheel) ||
            !std::isfinite(stickX) || !std::isfinite(stickY) || !std::isfinite(trigger) ||
            !std::isfinite(dt) || dt<=0. || view<0 || view>Seat) return;
        dt=std::min(dt,.125);
        const double scale=(view==Chase?1.:1.-.52*goal.zoom);
        const double yaw=(dx*.22+axis(stickX)*95.*dt)*scale;
        const double pitch=(-dy*.22+axis(stickY)*72.*dt)*scale;
        goal.zoom=std::clamp(goal.zoom+wheel*.125+axis(trigger)*.68*dt,0.,1.);
        if (view==Chase)
        {
            goal.yaw+=std::clamp(yaw,-180.,180.);
            // Rebase both ends together to preserve the direction of a drag.
            const double delta=goal.yaw-std::remainder(goal.yaw,360.);
            current.yaw-=delta;
            goal.yaw-=delta;
            goal.pitch=std::clamp(goal.pitch+pitch,-12.,49.);
        }
        else
        {
            const double limit=view==Seat ? 12. : 32.;
            goal.yaw=std::clamp(goal.yaw+yaw,-limit,limit);
            goal.pitch=std::clamp(goal.pitch+pitch,view==Seat?-11.:-13.,view==Seat?11.:19.);
        }
    }
    void advance(double dt)
    {
        if (!std::isfinite(dt) || dt<=0.) return;
        const double look=1.-std::exp(-18.*dt);
        current.yaw+=(goal.yaw-current.yaw)*look;
        current.pitch+=(goal.pitch-current.pitch)*look;
        current.zoom+=(goal.zoom-current.zoom)*(1.-std::exp(-12.*dt));
    }
    void reset() {current={};goal={};}
    double yaw() const {return current.yaw;}
    double pitch() const {return current.pitch;}
    double fov(int view) const
    {
        return view==Chase ? 61.-current.zoom*16. :
               view==Aisle ? 78.-current.zoom*36. :
               view==Seat ? 84.-current.zoom*35. : 87.-current.zoom*55.;
    }
    Position offset(int direction) const
    {
        // Keep the original trailing three-quarter view at neutral settings.
        constexpr double x=2350., y=1560., z=775.;
        const double horizontal=std::hypot(x,y);
        const double distance=std::hypot(horizontal,z)-current.zoom*860.;
        const double angle=std::atan2(-y,direction>0?-x:x)+current.yaw/DegPerRad;
        const double elevation=std::atan2(z,horizontal)+current.pitch/DegPerRad;
        const double level=distance*std::cos(elevation);
        return {std::cos(angle)*level,std::sin(angle)*level,distance*std::sin(elevation)};
    }
    static double axis(double value)
    {
        // Suppress small offsets on a resting controller.
        constexpr double deadZone=.15;
        const double fraction=(std::clamp(std::abs(value),deadZone,1.)-deadZone)/(1.-deadZone);
        return std::copysign(fraction,value);
    }
private:
    Motion current,goal;
};
} // namespace EBMRailCamera
