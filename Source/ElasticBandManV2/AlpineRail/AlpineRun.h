// Shared by the native UE actor and the portable passenger-service tests.
// Distances in cm along the 3D track, times in seconds. No engine dependencies.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace EBMAlpine
{
inline constexpr int NumStations = 6;
inline constexpr const char* Names[NumStations] = {
    "Zermatt GGB", "Findelbach", "Riffelalp", "Riffelberg", "Rotenboden", "Gornergrat"
};
inline constexpr double DegPerRad = 57.29577951308232;

struct Position
{
    double x = 0, y = 0, z = 0;
    Position operator+(Position b) const { return {x+b.x, y+b.y, z+b.z}; }
    Position operator-(Position b) const { return {x-b.x, y-b.y, z-b.z}; }
    Position operator*(double factor) const { return {x*factor, y*factor, z*factor}; }
    double length() const { return std::sqrt(x*x + y*y + z*z); }
    bool finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

struct Orientation
{
    Position point;
    double yaw = 0., pitch = 0.;
    static Orientation from(Position centre, Position chord)
    {
        return {centre, std::atan2(chord.y,chord.x)*DegPerRad,
                std::atan2(chord.z,std::hypot(chord.x,chord.y))*DegPerRad};
    }
    // Distance measured horizontally in the local station frame.
    Position platform(double along, double side, double top=58.) const
    {
        const double angle = yaw/DegPerRad;
        const double cs=std::cos(angle), sn=std::sin(angle);
        return point + Position{cs*along-sn*side, sn*along+cs*side, top+along*std::tan(pitch/DegPerRad)};
    }
};

struct Line
{
    std::vector<Position> vertices;
    std::vector<double> arc;
    std::array<int,NumStations> index{};
    std::array<double,NumStations> stop{};
    bool ready = false;

    bool assign(const std::vector<Position>& path, const std::array<int,NumStations>& stationIndices)
    {
        ready=false;
        if (path.size()<8 || path.size()>50000) return false;
        vertices=path;
        arc.assign(path.size(),0.);
        for (std::size_t i=0; i<vertices.size(); ++i)
        {
            const Position p=vertices[i];
            if (!p.finite() || std::abs(p.x)>1008000. || std::abs(p.y)>1008000. ||
                std::abs(p.z)>240000.) return false;
            if (!i) continue;
            const Position v=p-vertices[i-1];
            const double span=std::hypot(v.x,v.y);
            if (span<10. || span>1500. || std::abs(v.z)>span*.205) return false;
            arc[i]=arc[i-1]+v.length();
        }
        index=stationIndices;
        for (int s=0; s<NumStations; ++s)
        {
            const int k=index[s];
            if (k<1 || k>=static_cast<int>(vertices.size())-1) return false;
            stop[s]=arc[k];
            if (s>0 && stop[s]-stop[s-1]<12000.) return false;
        }
        ready=stop.front()>=2300. && arc.back()-stop.back()>=2300.;
        return ready;
    }

    Position at(double distance) const
    {
        if (!ready || !std::isfinite(distance)) return {};
        if (distance<=0.) return vertices.front();
        if (distance>=arc.back()) return vertices.back();
        const auto upper=std::upper_bound(arc.begin(),arc.end(),distance);
        const std::size_t i=static_cast<std::size_t>(upper-arc.begin()-1);
        return vertices[i]+(vertices[i+1]-vertices[i])*((distance-arc[i])/(arc[i+1]-arc[i]));
    }

    Orientation centre(double d) const
    {
        return Orientation::from(at(d),at(d+350.)-at(d-350.));
    }

    // The centre bogie stays on the rail. Each rigid half points from the
    // articulation to its outer bogie. The uphill cab never flips at terminals.
    Orientation coach(double d, bool uphillHalf) const
    {
        const double sign=uphillHalf ? 1. : -1.;
        const Position origin=at(d);
        return Orientation::from(origin,(at(d+sign*1315.)-origin)*sign);
    }

    Orientation station(int s) const
    {
        if (!ready || s<0 || s>=NumStations) return {};
        const int k=index[s];
        return Orientation::from(vertices[k],vertices[k+1]-vertices[k-1]);
    }
};

// Analytic S-curve with zero acceleration at both ends of the ramp.
// The integrated speed makes the final frame independent of the frame rate.
struct Schedule
{
    static constexpr double Dwell=15.;
    static constexpr double Turn=24.;
    static constexpr double DoorTime=1.6;
    static constexpr double Ramp=12.;
    static constexpr double Target=33.*60.;
    static constexpr double MaxUp=3000./3.6;
    static constexpr double MaxDown=2000./3.6;
    struct Sample { double distance; double speed; };
    double cruise=0., duration=0., length=0.;

    static Schedule leg(double segment, double full, int dir)
    {
        const double seconds=Target-(NumStations-2)*Dwell-(NumStations-1)*(2.*DoorTime+Ramp);
        const double speed=std::min(full/seconds,dir>0 ? MaxUp : MaxDown);
        return {speed,segment/speed+Ramp,segment};
    }

    Sample evaluate(double t) const
    {
        if (t<=0.) return {0.,0.};
        if (t>=duration) return {length,0.};
        const bool braking=t>duration-Ramp;
        const double q=braking ? duration-t : t;
        if (q>=Ramp) return {cruise*(t-Ramp*.5),cruise};
        const double u=q/Ramp;
        const double forward=cruise*Ramp*u*u*u*(1.-.5*u);
        return {braking ? length-forward : forward,cruise*u*u*(3.-2.*u)};
    }
};

// A travel preview compresses only the moving part of each leg. All
// reported times and advance() inputs are seconds on the player's clock.
// Distance and nominal velocity still come from the original S-curve.
enum class Pace : std::uint8_t { Timetable, Preview5 };
enum class Phase : std::uint8_t { Open, Closing, Moving, Opening };
enum class Result : std::uint8_t {
    Accepted, Unavailable, Riding, OffTrain, WrongStop, WrongDirection, BadDestination,
    NoPlatform, Unsafe, InsufficientFunds, DoorsShut, RefundOverflow
};

class Service
{
public:
    static constexpr int Ticket=2; // provisional whole journey in pounds
    bool start(const Line& track,Pace selected=Pace::Timetable)
    {
        *this=Service();
        if (!track.ready || (selected!=Pace::Timetable && selected!=Pace::Preview5)) return false;
        running=selected;
        distances=track.stop;
        if (distances.back()-distances.front()<750000. ||
            distances.back()-distances.front()>1100000.) return false;
        location=distances[0];
        online=true;
        return true;
    }
    bool ready() const {return online;}
    Pace pace() const {return running;}
    double motionRate() const {return running==Pace::Preview5 ? 5. : 1.;}
    double travelSeconds(const Schedule& route) const {return route.duration/motionRate();}
    bool riding() const {return destination>=0;}
    bool doorsOpen() const {return online && state==Phase::Open;}
    bool requestedExit() const {return riding() && doorsOpen() && current==destination;}
    bool held() const {return requestedExit() || (obstructed && doorsOpen());}
    int station() const {return current;}
    int next() const {return current+direction;}
    int way() const {return direction;}
    int target() const {return destination;}
    int boardedAt() const {return origin;}
    std::uint64_t arrivals() const {return stopsPassed;}
    Phase phase() const {return state;}
    // Geometry includes end clearance. Passenger positions begin at the
    // first station, not the outermost survey point used by the vehicles.
    double distance() const {return location;}
    double fromFirstStation() const {return location-distances.front();}
    double velocity() const {return signedSpeed;}
    double door() const
    {
        if (!online || state==Phase::Moving) return 0.;
        if (state==Phase::Open) return 1.;
        const double u=std::clamp(elapsed/Schedule::DoorTime,0.,1.);
        const double extent=u*u*(3.-2.*u);
        return state==Phase::Closing ? 1.-extent : extent;
    }

    double remaining() const {return online ? std::max(0.,phaseTime()-elapsed) : 0.;}
    double secondsToNextOpen() const
    {
        if (!online) return 0.;
        if (state==Phase::Opening) return remaining();
        if (state==Phase::Moving) return remaining()+Schedule::DoorTime;
        return remaining()+travelSeconds(leg())+Schedule::DoorTime+
               (state==Phase::Open ? Schedule::DoorTime : 0.);
    }
    bool serves(int from,int to) const
    {
        return online && doorsOpen() && from==current && validStop(to) && (to-from)*direction>0;
    }

    Result board(int from, int to, int& pounds, bool onPlatform, bool safe)
    {
        if (!online) return Result::Unavailable;
        if (riding()) return Result::Riding;
        if (!validStop(from) || !validStop(to) || from==to) return Result::BadDestination;
        if (!onPlatform) return Result::NoPlatform;
        if (!safe || obstructed) return Result::Unsafe;
        if (!doorsOpen()) return Result::DoorsShut;
        if (from!=current) return Result::WrongStop;
        if (!serves(from,to)) return Result::WrongDirection;
        if (pounds<Ticket) return Result::InsufficientFunds;
        pounds-=Ticket;
        destination=to;
        origin=from;
        // A last-second boarding must leave enough time to clear the threshold.
        elapsed=std::min(elapsed,phaseTime()-3.);
        return Result::Accepted;
    }

    Result exit(int& pounds, bool clearFloor)
    {
        if (!online) return Result::Unavailable;
        if (!riding()) return Result::OffTrain;
        if (!doorsOpen()) return Result::DoorsShut;
        if (!clearFloor) return Result::Unsafe;
        if (current==origin)
        {
            if (pounds>INT32_MAX-Ticket) return Result::RefundOverflow;
            pounds+=Ticket;
        }
        destination=origin=-1;
        elapsed=std::min(elapsed,phaseTime()-2.);
        return Result::Accepted;
    }

    // Re-open instead of closing on a platform obstruction. Once underway
    // a stray occupancy trigger can never open the doors on the line.
    void threshold(bool occupied)
    {
        if (!online) return;
        obstructed=occupied;
        if (occupied && state==Phase::Closing)
        {
            elapsed=Schedule::DoorTime-elapsed;
            state=Phase::Opening;
            reopening=true;
        }
    }

    void advance(double dt)
    {
        if (!online || !std::isfinite(dt) || dt<=0. || dt>86400.) return;
        while (dt>0. && !held())
        {
            const double left=remaining();
            if (dt<left)
            {
                elapsed+=dt;
                if (state==Phase::Moving) sampleLeg();
                return;
            }
            dt-=left;
            finishPhase();
        }
    }

    // A single-player wait or ride skip advances exactly the same phases as
    // normal play. Only stop dwell/travel time is elided. Money never changes.
    Result waitFor(int from,int to,bool onPlatform)
    {
        if (!online) return Result::Unavailable;
        if (riding()) return Result::Riding;
        if (!validStop(from) || !validStop(to) || from==to) return Result::BadDestination;
        if (!onPlatform) return Result::NoPlatform;
        if (obstructed) return Result::Unsafe;
        for (int i=0; i<=8*NumStations; ++i)
        {
            if (serves(from,to))
            {
                elapsed=0.;
                return Result::Accepted;
            }
            finishPhase();
        }
        return Result::Unavailable;
    }
    // Advance a paid journey only to the next fully open platform. Keep
    // the original ticket and normal dwell for connections and early exit.
    // An opening door belongs to this arrival, even after direction flips.
    Result nextCall()
    {
        if (!online) return Result::Unavailable;
        if (!riding()) return Result::OffTrain;
        if (obstructed || reopening) return Result::Unsafe;
        if (requestedExit()) return Result::WrongStop;
        auto preview=*this;
        for (int i=0; i<4; ++i)
        {
            preview.finishPhase();
            if (preview.doorsOpen())
            {
                if (preview.arrivals()!=arrivals()+1 || preview.velocity()!=0.)return Result::Unsafe;
                *this=preview;
                return Result::Accepted;
            }
        }
        return Result::Unavailable;
    }
    Result skip()
    {
        if (!online) return Result::Unavailable;
        if (!riding()) return Result::OffTrain;
        if (obstructed) return Result::Unsafe;
        for (int i=0; i<=4*NumStations; ++i)
        {
            if (requestedExit()) return Result::Accepted;
            finishPhase();
        }
        return Result::Unavailable;
    }

private:
    std::array<double,NumStations> distances{};
    int current=0, direction=1, destination=-1, origin=-1;
    Pace running=Pace::Timetable;
    Phase state=Phase::Open;
    bool online=false, obstructed=false, reopening=false;
    std::uint64_t stopsPassed=0;
    double location=0., signedSpeed=0., elapsed=0.;

    static bool validStop(int i) {return i>=0 && i<NumStations;}
    Schedule leg() const
    {
        return Schedule::leg(std::abs(distances[next()]-distances[current]),
                             distances.back()-distances.front(),direction);
    }
    double phaseTime() const
    {
        if (state==Phase::Closing || state==Phase::Opening) return Schedule::DoorTime;
        if (state==Phase::Moving) return travelSeconds(leg());
        return (current==0 || current==NumStations-1) ? Schedule::Turn : Schedule::Dwell;
    }
    void sampleLeg()
    {
        const auto v=leg().evaluate(elapsed*motionRate());
        location=distances[current]+direction*v.distance;
        signedSpeed=direction*v.speed;
    }
    void finishPhase()
    {
        elapsed=0.;
        switch (state)
        {
        case Phase::Open: state=Phase::Closing; break;
        case Phase::Closing: state=Phase::Moving; break;
        case Phase::Moving:
            current+=direction;
            location=distances[current];
            signedSpeed=0.;
            if (current==NumStations-1 || current==0) direction=-direction;
            state=Phase::Opening;
            break;
        case Phase::Opening:
            state=Phase::Open;
            if (!reopening) ++stopsPassed;
            reopening=false;
            break;
        }
    }
};
} // namespace EBMAlpine
