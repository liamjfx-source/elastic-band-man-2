#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

// Presentation and launch planning only. All distances are Unreal centimetres.
namespace EBMStretchTarget
{
struct Point { double x=0, y=0, z=0; };
inline bool Finite(double v)
{
    static_assert(sizeof(double)==sizeof(std::uint64_t) && std::numeric_limits<double>::is_iec559);
    std::uint64_t bits; std::memcpy(&bits,&v,sizeof(bits));
    return (bits&0x7ff0000000000000ull)!=0x7ff0000000000000ull;
}
inline bool Valid(Point p) { return Finite(p.x)&&Finite(p.y)&&Finite(p.z); }
inline double Unit(double v) { return Finite(v)?std::clamp(v,0.0,1.0):0.0; }
inline int Level(int l) { return std::clamp(l,1,1000); }
struct Limits { double horizontal, vertical; };
// Provisional balance: retain the existing grapple horizontal progression;
// a beginner can reach ordinary roofs, with higher buildings earned by XP.
inline Limits MaxReach(int l) { l=Level(l); return {1200.0+18.0*l,800.0+6.0*l}; }
inline constexpr double BasePower=0.32;
inline double Power(double charge) { return BasePower+(1.0-BasePower)*Unit(charge); }
inline double ChargeNeeded(double cost) { return Unit((cost-BasePower)/(1.0-BasePower)); }
inline double Horizontal(Point a,Point b) { return std::hypot(b.x-a.x,b.y-a.y); }
inline double Distance(Point a,Point b) { return std::hypot(Horizontal(a,b),b.z-a.z); }
inline double ReachCost(Point a,Point b,int level)
{
    if(!Valid(a)||!Valid(b)) return 1e9;
    const auto r=MaxReach(level);
    return std::hypot(Horizontal(a,b)/r.horizontal,std::abs(b.z-a.z)/r.vertical);
}
enum class Result { NoTarget, TooClose, OutOfRange, Charging, Blocked, Ready };
inline Result Range(Point start,Point end,int level,double charge)
{
    if(!Valid(start)||!Valid(end)) return Result::NoTarget;
    if(Distance(start,end)<100.0) return Result::TooClose;
    const double cost=ReachCost(start,end,level);
    if(!Finite(cost)||cost>1.0+1e-9) return Result::OutOfRange;
    return cost<=Power(charge)+1e-9?Result::Ready:Result::Charging;
}
// A ballistic plan exactly ends at the requested capsule centre, with no
// range clamping or substitute target. Gravity must match the native mover.
struct Arc
{
    Point start{},end{},velocity{};
    double seconds=0,gravity=0,apex=0;
    int segments=0;
    bool Valid() const { return seconds>0 && segments>0; }
    Point At(double t) const
    {
        if(!Valid()||!Finite(t)||t<=0) return start;
        if(t>=seconds) return end;
        return {start.x+velocity.x*t,start.y+velocity.y*t,
                start.z+velocity.z*t-0.5*gravity*t*t};
    }
};
inline Arc MakeArc(Point a,Point b,double gravity,double extraHeight)
{
    if(!Valid(a)||!Valid(b)||!Finite(gravity)||gravity<100||gravity>10000||
       !Finite(extraHeight)||extraHeight<100||extraHeight>25000||Distance(a,b)>50000) return {};
    const double horizontal=Horizontal(a,b);
    const double apex=(std::max)(a.z,b.z)+extraHeight;
    const double up=std::sqrt(2.0*(apex-a.z)/gravity),down=std::sqrt(2.0*(apex-b.z)/gravity);
    const double t=up+down;
    if(!Finite(t)||t<0.05||t>45.0) return {};
    const Point v{(b.x-a.x)/t,(b.y-a.y)/t,gravity*up};
    if(!Valid(v)) return {};
    // <= 1/60 s chord time; capsule sweeps cover continuous line segments.
    // Additional spatial sampling bounds horizontal distance per segment.
    const int n=static_cast<int>(std::ceil((std::max)(t*60.0,horizontal/60.0)));
    if(n<1||n>4096) return {};
    return {a,b,v,t,gravity,apex,n};
}
struct Preview { Result result=Result::NoTarget; Arc arc{}; };
// Try successively higher arcs to clear a facade/parapet. The caller must
// sweep the actual capsule, including landing support. No untested fallback.
template<class Clear>
Preview Choose(Point a,Point b,int level,double charge,double gravity,Clear&& clear)
{
    Preview out; out.result=Range(a,b,level,charge);
    if(out.result==Result::NoTarget||out.result==Result::TooClose) return out;
    const double rise=(std::max)(0.0,b.z-a.z);
    const double base=(std::max)(150.0,Horizontal(a,b)*0.14+rise*0.10);
    for(double scale:{1.0,1.7,2.6,4.0})
    {
        const Arc arc=MakeArc(a,b,gravity,base*scale);
        if(!arc.Valid()) continue;
        if(!out.arc.Valid()) out.arc=arc;
        if(out.result!=Result::Ready) return out; // show desired path; never launch yet
        if(clear(arc)) return {Result::Ready,arc};
    }
    if(out.result==Result::Ready) out.result=Result::Blocked;
    return out;
}
// A single press belongs to exactly one owner: tap, orbit, or stretch.
// Once a hold is accepted, mouse motion updates the target, not camera yaw.
enum class Phase { Idle, Pending, Orbit, Charging, Cancelled };
enum class Release { None, Click, EndOrbit, Launch, Cancel };
class Pointer
{
    Phase phase=Phase::Idle;
    double x0=0,y0=0,elapsed=0;
public:
    static constexpr double HoldSeconds=0.18, FullChargeSeconds=0.90, DragPixels=8.0;
    Phase State() const { return phase; }
    double Charge() const { return phase==Phase::Charging?Unit((elapsed-HoldSeconds)/FullChargeSeconds):0; }
    void Reset() { *this=Pointer{}; }
    void Press(double x,double y,bool allowed)
    {
        if(phase!=Phase::Idle) return;
        elapsed=0; x0=x; y0=y;
        phase=allowed&&Finite(x)&&Finite(y)?Phase::Pending:Phase::Cancelled;
    }
    // V, RT and the on-screen Ping control already have a single purpose.
    // They can move the aim point immediately without becoming an orbit.
    void PressAim(bool allowed)
    {
        if(phase!=Phase::Idle) return;
        elapsed=HoldSeconds;
        phase=allowed?Phase::Charging:Phase::Cancelled;
    }
    Phase Tick(double x,double y,double dt,bool allowed)
    {
        if(phase==Phase::Idle||phase==Phase::Cancelled) return phase;
        if(!allowed||!Finite(x)||!Finite(y)||!Finite(dt)||dt<0)
            return phase=Phase::Cancelled;
        if(phase==Phase::Orbit) return phase;
        elapsed+=(std::min)(dt,0.25);
        if(phase==Phase::Pending)
        {
            // Early intentional drag is still camera orbit; after threshold
            // the accepted stretch owns pointer movement until release.
            if(elapsed>=HoldSeconds) return phase=Phase::Charging;
            if(std::hypot(x-x0,y-y0)>=DragPixels) return phase=Phase::Orbit;
        }
        return phase;
    }
    Release Finish(bool allowed,bool freshReady)
    {
        const Phase before=phase; Reset();
        if(before==Phase::Idle) return Release::None;
        if(!allowed||before==Phase::Cancelled) return Release::Cancel;
        if(before==Phase::Pending) return Release::Click;
        if(before==Phase::Orbit) return Release::EndOrbit;
        return freshReady?Release::Launch:Release::Cancel;
    }
};
}

