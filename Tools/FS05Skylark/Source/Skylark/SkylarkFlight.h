// Four Shores / Meridian Spires. Centimetres and seconds, +X nose, +Y right.
// Shared by the native adapter and its test fixture. Movement is the player
// Skylark from EBMMeridianCar (#101), separated from the old map and pawn.
#pragma once

#include <cstdint>

namespace fs05::skylark {

struct Point {
    double x = 0, y = 0, z = 0;
    Point operator+(Point p) const { return {x+p.x, y+p.y, z+p.z}; }
    Point operator-(Point p) const { return {x-p.x, y-p.y, z-p.z}; }
    Point operator*(double k) const { return {x*k, y*k, z*k}; }
    bool valid() const;
    double flat() const;
    double length() const;
};

struct Pose {
    Point centre{};
    double yaw = 0;  // degrees
    Point nose() const;
    Point right() const;
    bool valid() const;
};

// Bottom of cell is 5 cm above wheel contact. The extra upper span permits
// the banking passenger cabin. The wider ground box covers the turning tyres.
inline constexpr double Ride = 83;
inline constexpr double GroundWidth = 121;
inline constexpr double FanWidth = 165;
inline constexpr double HalfLength = 241;
inline constexpr double Low = 78;
inline constexpr double High = 104;
inline constexpr double Slow = 30;
inline constexpr double BoardReach = 395;
inline constexpr double MaxLift = 1700;
inline constexpr double MaxAir = 6250;
inline constexpr double MaxRoad = 3250;
inline constexpr double Braking = 2600;
inline constexpr double Reverse = 820;
inline constexpr double StepLimit = 1. / 90.;

struct Box {
    Point min{}, max{};
    bool valid() const;
    bool holds(Pose at, double halfWidth, double margin=0) const;
};

using Pad = std::uint32_t;
inline constexpr Pad NoPad = 0;

struct Surface {
    double floorZ = 0;
    Pad pad = NoPad;   // 0 is never a valid touchdown
    bool road = false; // an explicitly driveable strip, not arbitrary scenery
    bool walk = false;
};

struct Person {
    Point centre{};
    double radius = 0, halfHeight = 0;
    bool valid() const;
};

// A hit on unapproved geometry still blocks travel. floor() returns true only
// for static, supported surfaces. clear() must cover the entire swept hull,
// resident details, in-flight traffic and other parked vehicles. Fail closed.
class Space {
public:
    virtual ~Space() = default;
    virtual bool clear(Pose from, Point to, double halfWidth, double turnMargin) const = 0;
    virtual bool floor(Point from, double depth, Surface& hit) const = 0;
    virtual bool line(Point from, Point to) const = 0;
    virtual bool door(Point from, Point to, double radius, double halfHeight) const = 0;
};

enum class Mode : std::uint8_t { Parked, Driving, Airborne };
enum class Advice : std::uint8_t {
    Board, Release, Drive, Fly, OverPad, Above, Blocked, Boundary, GroundEdge,
    SlowDown, Align, Landing, Landed, AirExit, Door, Pause, Input, Clearance
};
enum class Event : std::uint8_t { None, Lifted, TouchedDown, ExitReady };

struct Intent {
    double throttle = 0, steer = 0, lift = 0;
    bool brake = false, exit = false;
    double approachLimit = MaxAir;
    bool neutral() const;
    bool valid() const;
};

struct Motion {
    Pose pose{};
    Mode mode = Mode::Parked;
    double speed = 0, climb = 0, charge = 100, fans = 0, spin = 0, yoke = 0;
    Pad underneath = NoPad;
    bool aligned = false;
    bool braking = false;
    bool airborne() const { return mode == Mode::Airborne; }
    bool occupied() const { return mode != Mode::Parked; }
};

struct Decision {
    Event event = Event::None;
    Point dismount{}; // A request. Only finishExit after the host commits.
};

class Flight {
public:
    // Position is the middle of the actual vehicle, not the ground point.
    bool park(Pose at, const Box& district, Pad bay, const Space& world);
    bool canBoard(const Person& person, const Space& world) const;
    bool board(const Person& person, const Space& world);
    Decision drive(double seconds, Intent input, const Space& world);
    bool finishExit(bool restored);
    void suspend();  // loses held input, leaves the seat and its pose intact
    const Motion& motion() const { return car; }
    Advice tip() const { return hint; }
    bool ready() const { return installed; }
    bool wantsRelease() const { return waitNeutral; }
    static const char* message(Advice tip);

private:
    Motion car{};
    Box bounds{};
    Person rider{};
    Advice hint = Advice::Board;
    double hintTime = 0;
    bool installed = false, waitNeutral = true, lastExit = false, pendingExit = false;
    double climbTarget = 0;
    bool riseAssist = false;
    void say(Advice reason, double seconds=0.85);
    bool support(Pose p, double depth, bool land, const Space& world, Surface& result) const;
    bool path(Pose p, Point to, bool air, const Space& world, double margin=0) const;
    bool stepMove(Point to, const Space& world);
    bool findExit(const Space& world, Point& out) const;
    Event step(double dt, Intent input, const Space& world);
};

} // namespace fs05::skylark
