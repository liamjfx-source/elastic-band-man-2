#pragma once

#include <array>
#include <cmath>

// No character transforms here. The controller can only request movement
// input. Continuous, supported travel in both directions is required.
namespace R48Walk
{
constexpr int Limit=1024;
constexpr double Radius=38.,HalfHeight=90.,Stand=92.15;
struct Point { double X=0.,Y=0.,Z=0.; };
struct Input { double X=0.,Y=0.; };
struct State
{
    Point Foot;
    double Speed=0.;
    bool Grounded=false;
};
enum class Result { Settling,Start,Steer,Pause,Return,Done,Lost,Stalled,Unsupported,Discontinuous,Invalid };

struct Guide
{
    std::array<Point,Limit> Path{};
    int Count=0,Target=0,Sign=1,Frames=0,Stable=0;
    double Length=0.,Covered=0.,Clock=0.,Idle=0.,Stopped=0.;
    double PeakDrift=0.,PeakHeight=0.,MaxSpeed=0.;
    Point Last{};
    bool Ready=false,Finished=false;

    static double flat(Point A,Point B) {return std::hypot(A.X-B.X,A.Y-B.Y);}
    static bool finite(Point P)
    {
        return std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z);
    }
    bool add(Point P)
    {
        if(Ready || Count>=Limit || !finite(P) || std::abs(P.X-4838.)>9001. ||
           std::abs(P.Y-59047.)>9001. || std::abs(P.Z-2196.59148)>=1700.)return false;
        if(!Count)
        {
            if(P.X!=4838. || P.Y!=59047. || P.Z<2061.59 || P.Z>2141.60)return false;
        }
        else
        {
            const Point A=Path[Count-1];
            const double D=flat(P,A);
            const double H=std::abs(P.Z-A.Z);
            if((P.X!=A.X && P.Y!=A.Y) || (D!=25. && D!=100.) ||
               H>(D==25.?15.56:12.11))return false;
            Length+=std::hypot(D,H);
        }
        Path[Count++]=P;
        return true;
    }

    bool begin()
    {
        if(Ready || Count<5 || Length<1000. || Length>24000. ||
           flat(Path[0],Path[Count-1])<800.)return false;
        Ready=true;
        Last=Path[0];
        return true;
    }

    Result advance(State S,double Dt,Input& Drive)
    {
        Drive={};
        if(!Ready || Finished || !finite(S.Foot) || !std::isfinite(S.Speed) || S.Speed<0. ||
           !std::isfinite(Dt) || Dt<0. || Dt>.5 || S.Speed>470.)return Result::Invalid;
        Clock+=Dt;
        ++Frames;
        if(Clock>500.)return Result::Stalled;
        if(S.Speed>MaxSpeed)MaxSpeed=S.Speed;
        if(!Target && Sign==1)
        {
            if(flat(S.Foot,Path[0])>5. || std::abs(S.Foot.Z-Path[0].Z)>8.)return Result::Lost;
            if(!S.Grounded || S.Speed>2.)Stable=0;
            else ++Stable;
            if(Clock>4. && Stable<5)return Result::Unsupported;
            if(Stable<5)return Result::Settling;
            Last=S.Foot;
            Target=1;
            Stable=0;
            return Result::Start;
        }
        if(!S.Grounded)return Result::Unsupported;
        const double Moved=flat(S.Foot,Last);
        if(Moved>470.*Dt+4. || std::abs(S.Foot.Z-Last.Z)>Moved*.62+10.)return Result::Discontinuous;
        Covered+=std::hypot(Moved,S.Foot.Z-Last.Z);
        Last=S.Foot;
        const Point A=Path[Target-Sign],B=Path[Target];
        const double D=flat(B,A);
        const double Projection=((S.Foot.X-A.X)*(B.X-A.X)+(S.Foot.Y-A.Y)*(B.Y-A.Y))/(D*D);
        const double T=Projection<0.?0.:(Projection>1.?1.:Projection);
        const Point Nearest{A.X+T*(B.X-A.X),A.Y+T*(B.Y-A.Y),A.Z+T*(B.Z-A.Z)};
        const double Drift=flat(S.Foot,Nearest),Height=std::abs(S.Foot.Z-Nearest.Z);
        if(Drift>PeakDrift)PeakDrift=Drift;
        if(Height>PeakHeight)PeakHeight=Height;
        if(Drift>18. || Height>18.)return Result::Lost;
        Idle+=Dt;
        if(Idle>6.)return Result::Stalled;

        const bool Terminal=Target+Sign<0 || Target+Sign>=Count;
        const double Gap=flat(B,S.Foot);
        if(Gap<=(Terminal?4.:7.))
        {
            if(Terminal)
            {
                if(S.Speed<2.){++Stable;Stopped+=Dt;}
                else {Stable=0;Stopped=0.;}
                if(Stopped<.35 || Stable<5)return Result::Pause;
                if(Sign==1)
                {
                    Sign=-1;
                    --Target;
                    Idle=Stopped=0.;
                    Stable=0;
                    return Result::Return;
                }
                if(Covered<1.55*Length || Covered>2.55*Length)return Result::Discontinuous;
                Finished=true;
                return Result::Done;
            }
            Target+=Sign;
            Idle=0.;
        }
        const Point Next=Path[Target];
        const double Distance=flat(S.Foot,Next);
        if(Distance<=0.)return Result::Invalid;
        // Ease into the next waypoint. Engine braking, slope and collision
        // stay in charge even at the final step and during the turnaround.
        const double Ratio=Distance<42.?Distance/42.:1.;
        const double Scale=(.08+.33*Ratio)/Distance;
        Drive={(Next.X-S.Foot.X)*Scale,(Next.Y-S.Foot.Y)*Scale};
        return Result::Steer;
    }
};
}
