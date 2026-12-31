#include "SkylarkFlight.h"

#include <algorithm>
#include <cmath>

namespace fs05::skylark {
namespace {
constexpr double Rad = 0.017453292519943295;
constexpr double StandOff = 350;  // #101 take-off sweep, also the tap-to-rise height
constexpr double FoldHeight = 360;
constexpr double OnPadRate = 14;

double approach(double current, double wanted, double step) {
    return current + std::clamp(wanted-current, -step, step);
}

bool floorHit(const Space& space, Point origin, double depth, Surface& out) {
    return origin.valid() && depth > 0 && space.floor(origin, depth, out) &&
           std::isfinite(out.floorZ) && out.floorZ <= origin.z &&
           out.floorZ >= origin.z - depth - 0.01;
}

bool validNumber(double value) {
    return std::isfinite(value) && std::abs(value) < 1.e10;
}
}

bool Point::valid() const { return validNumber(x) && validNumber(y) && validNumber(z); }
double Point::flat() const { return std::hypot(x, y); }
double Point::length() const { return std::hypot(x, y, z); }
Point Pose::nose() const { return {std::cos(yaw*Rad), std::sin(yaw*Rad), 0}; }
Point Pose::right() const { return {-std::sin(yaw*Rad), std::cos(yaw*Rad), 0}; }
bool Pose::valid() const { return centre.valid() && validNumber(yaw); }

bool Box::valid() const {
    return min.valid() && max.valid() && max.x > min.x && max.y > min.y && max.z > min.z;
}

bool Box::holds(Pose p, double width, double extra) const {
    if (!valid() || !p.valid() || !validNumber(width) || width <= 0 ||
        !validNumber(extra) || extra < 0) return false;
    const auto n = p.nose();
    const double dx = std::abs(n.x)*(HalfLength+extra) + std::abs(n.y)*(width+extra);
    const double dy = std::abs(n.y)*(HalfLength+extra) + std::abs(n.x)*(width+extra);
    const auto c = p.centre;
    return c.x-dx >= min.x && c.x+dx <= max.x && c.y-dy >= min.y && c.y+dy <= max.y &&
           c.z-Low >= min.z && c.z+High <= max.z;
}

bool Person::valid() const {
    return centre.valid() && std::isfinite(radius) && radius > 0 && radius <= halfHeight &&
           std::isfinite(halfHeight) && halfHeight < BoardReach;
}

bool Intent::neutral() const {
    return std::abs(throttle) <= .01 && std::abs(steer) <= .01 &&
           std::abs(lift) <= .01 && !brake && !exit;
}
bool Intent::valid() const {
    return std::isfinite(throttle) && std::isfinite(steer) && std::isfinite(lift) &&
           std::isfinite(approachLimit) && approachLimit>=0. && approachLimit<=MaxAir;
}

void Flight::say(Advice reason, double seconds) {
    hint = reason;
    hintTime = seconds;
}

bool Flight::support(Pose p, double depth, bool land, const Space& world, Surface& out) const {
    Surface centre;
    if (!floorHit(world, p.centre, depth, centre)) return false;
    if (!centre.pad && (land || !centre.road)) return false;
    double low = centre.floorZ, high = centre.floorZ;
    const auto forward = p.nose(), right = p.right();
    for (double side : {-1., 1.}) for (double end : {-1., 1.}) {
        // Inner tyre contacts from #101, plus the outer edges when landing.
        const int samples = land ? 2 : 1;
        for (int i = 0; i < samples; ++i) {
            const auto sample = p.centre + forward*(end*(i ? 224. : 157.)) +
                                right*(side*(i ? 116. : 90.));
            Surface corner;
            if (!floorHit(world, sample, depth, corner) ||
                (land ? corner.pad != centre.pad : !corner.road && !corner.pad)) return false;
            low = std::min(low, corner.floorZ);
            high = std::max(high, corner.floorZ);
        }
    }
    out = centre;
    out.floorZ = high;
    return high-low <= (land ? 18. : 48.);
}

bool Flight::path(Pose p, Point to, bool air, const Space& world, double margin) const {
    const double width = air ? FanWidth : GroundWidth;
    return bounds.holds(p, width, margin) && bounds.holds({to, p.yaw}, width, margin) &&
           world.clear(p, to, width, margin);
}

bool Flight::stepMove(Point to, const Space& world) {
    if ((to-car.pose.centre).length() < 1.e-8) return true;
    const double width = car.airborne() ? FanWidth : GroundWidth;
    if (!bounds.holds({to, car.pose.yaw}, width)) {
        say(Advice::Boundary);
        return false;
    }
    if (!path(car.pose, to, car.airborne(), world)) {
        say(Advice::Blocked);
        return false;
    }
    car.pose.centre = to;
    return true;
}

bool Flight::park(Pose at, const Box& district, Pad bay, const Space& world) {
    if (installed || !bay || !district.holds(at, FanWidth)) return false;
    at.yaw = std::remainder(at.yaw, 360.);
    Surface hit;
    if (!support(at, Ride+36, true, world, hit) || hit.pad != bay ||
        std::abs(at.centre.z-hit.floorZ-Ride) > 1.) return false;
    bounds = district;
    if (!path(at, at.centre+Point{0,0,StandOff}, true, world)) return false;
    car.pose = at;
    car.underneath = bay;
    car.aligned = true;
    installed = true;
    return true;
}

bool Flight::canBoard(const Person& person, const Space& world) const {
    if (!installed || car.occupied() || !person.valid() ||
        (person.centre-car.pose.centre).length() > BoardReach ||
        !world.line(person.centre, car.pose.centre)) return false;
    Surface surface;
    return support(car.pose, Ride+48, false, world, surface) &&
           std::abs(car.pose.centre.z-surface.floorZ-Ride) <= 1. &&
           path(car.pose, car.pose.centre, false, world);
}

bool Flight::board(const Person& person, const Space& world) {
    if (!canBoard(person, world)) return false;
    rider = person;
    car.mode = Mode::Driving;
    car.speed = car.climb = 0;
    pendingExit = false;
    riseAssist = false;
    waitNeutral = true;
    lastExit = true;
    say(Advice::Release);
    return true;
}

bool Flight::findExit(const Space& world, Point& out) const {
    const double r = rider.radius, h = rider.halfHeight;
    Surface supportNow;
    if (car.airborne() || std::abs(car.speed) > Slow ||
        !support(car.pose, Ride+48, false, world, supportNow) ||
        std::abs(car.pose.centre.z-supportNow.floorZ-Ride) > 1.) return false;
    const Point c = car.pose.centre;
    for (double side : {1., -1.}) {
        const auto doorSide = car.pose.right()*side;
        const auto from = c + doorSide*(GroundWidth+r+56) + Point{0,0,35};
        Surface floor;
        if (!floorHit(world, from, 190, floor) || !floor.walk ||
            std::abs(floor.floorZ-supportNow.floorZ) > 32) continue;
        Point spot{from.x, from.y, floor.floorZ+h+5};
        if (spot.x-r < bounds.min.x || spot.y-r < bounds.min.y || spot.z-h < bounds.min.z ||
            spot.x+r > bounds.max.x || spot.y+r > bounds.max.y || spot.z+h > bounds.max.z ||
            !world.door({c.x,c.y,spot.z}, spot, r, h)) continue;
        bool safe = true;
        for (int k=0; k<8; ++k) {
            const Point offset = Pose{{}, double(k)*45}.nose()*r;
            Surface edge;
            if (!floorHit(world, spot+offset, h+22, edge) || !edge.walk ||
                std::abs(edge.floorZ-floor.floorZ) > 16) { safe = false; break; }
        }
        if (safe) { out = spot; return true; }
    }
    return false;
}

bool Flight::finishExit(bool restored) {
    if (!pendingExit || car.mode != Mode::Driving) return false;
    pendingExit = false;
    if (!restored) { say(Advice::Door); return false; }
    car.mode = Mode::Parked;
    car.speed = car.climb = car.yoke = 0;
    car.braking = false;
    rider = {};
    say(Advice::Board, 0);
    return true;
}

void Flight::suspend() {
    if (!car.occupied()) return;
    car.speed = car.climb = car.yoke = 0;
    car.braking = true;
    riseAssist = false;
    lastExit = waitNeutral = true;
    pendingExit = false;
    say(Advice::Pause);
}

Event Flight::step(double dt, Intent input, const Space& world) {
    // Preserve the one-axis throttle, reserve power and road/air steering of
    // MeridianDrive::Step. Descending over a real pad also applies the brake.
    const bool descend = input.lift < -.1;
    const bool overPad = descend && car.underneath;
    car.braking = input.brake || overPad;
    const double cap = car.charge <= 0 ? (car.airborne() ? 1050. : 700.) :
                                          (car.airborne() ? MaxAir : MaxRoad);
    const double wanted = car.braking ? 0 : input.throttle*(input.throttle<0 ? Reverse :
                                     std::min(input.approachLimit,cap));
    car.braking = car.braking || car.speed>input.approachLimit;
    const double rate = car.braking ? Braking : (input.throttle*car.speed<0 ? 2000. :
                        (std::abs(input.throttle)<.01 ? 540. : 1040.));
    car.speed = approach(car.speed, wanted, rate*dt);
    const double roadYaw = std::clamp(car.speed/470., -1., 1.) *
                           (87.-53.*std::clamp(std::abs(car.speed)/MaxRoad, 0., 1.));
    const double turn = input.steer*(car.airborne() ? 68. : roadYaw)*dt;
    if (std::abs(turn) > 1.e-8) {
        // Every intervening orientation fits inside the old box expanded by
        // the maximum distance travelled by a corner during the arc.
        const double radius = std::hypot(HalfLength, car.airborne() ? FanWidth : GroundWidth);
        const double margin = 2.*radius*std::sin(std::abs(turn)*Rad*.5);
        Pose turned = car.pose;
        turned.yaw = std::remainder(turned.yaw+turn, 360.);
        Surface floor;
        if (path(car.pose, car.pose.centre, car.airborne(), world, margin) &&
            (car.airborne() || (support(turned, Ride+48, false, world, floor) &&
             std::abs(turned.centre.z-floor.floorZ-Ride) <= 1.))) car.pose = turned;
        else say(Advice::Blocked);
    }
    const Point origin = car.pose.centre;
    Event event = Event::None;
    if (!car.airborne() && input.lift>.1) {
        const Point top = origin+Point{0,0,StandOff};
        if (path(car.pose, top, true, world)) {
            car.mode = Mode::Airborne;
            car.climb = 300;
            riseAssist = true;
            climbTarget = top.z;
            say(Advice::Fly, 1.5);
            event = Event::Lifted;
        } else say(Advice::Above);
    }

    if (car.airborne()) {
        // A short tap clears the wheels. Down or brake always cancels this
        // assist. Holding Up continues freely beyond the initial hover.
        if (descend || input.brake || origin.z >= climbTarget) riseAssist = false;
        const double lift = riseAssist ? 1. : input.lift;
        const double vertical = lift*(car.charge>0 ? MaxLift : 700.);
        car.climb = approach(car.climb, vertical, dt*(lift==0 ? 3600. : 2400.));
        double rise = car.climb*dt;
        if (riseAssist && input.lift<=.1 && origin.z+rise >= climbTarget) {
            rise = climbTarget-origin.z;
            riseAssist = false;
            car.climb = 0;
        }
        if (origin.z+rise > bounds.max.z-High) {
            rise = std::max(0., bounds.max.z-High-origin.z);
            car.climb = 0;
            riseAssist = false;
            say(Advice::Boundary);
        }
        bool folding = false;
        if (descend || rise < 0) {
            Surface pad;
            const double depth = FoldHeight+std::max(0., -rise);
            const bool safe = support(car.pose, depth, true, world, pad);
            folding = descend && safe && std::abs(car.speed) < 270;
            Surface below;
            if (rise < 0 && floorHit(world, origin, depth, below)) {
                const double rideZ = (safe ? pad.floorZ : below.floorZ)+Ride;
                if (origin.z+rise <= rideZ+1) {
                    if (folding && car.fans <= 1. && std::abs(car.speed) <= Slow &&
                        stepMove({origin.x,origin.y,rideZ}, world)) {
                        car.mode = Mode::Driving;
                        car.speed = car.climb = car.fans = 0;
                        car.underneath = pad.pad;
                        car.aligned = true;
                        car.braking = true;
                        say(Advice::Landed, 2.);
                        return Event::TouchedDown;
                    }
                    // Hold clear of an edge. Never snap to a floor above the
                    // car, accept a roof by height alone or squeeze the fans.
                    rise = std::min(0., std::max(rise, rideZ+2.-origin.z));
                    car.climb = 0;
                    say(!safe ? Advice::Align : (folding ? Advice::Landing : Advice::SlowDown));
                }
            }
        }
        car.fans = approach(car.fans, folding ? 0. : 90., 220.*dt);
        if (!stepMove(origin+Point{0,0,rise}, world)) {
            car.climb = 0;
            riseAssist = false;
        }
        if (!stepMove(car.pose.centre+car.pose.nose()*(car.speed*dt), world)) car.speed = 0;
    } else if (std::abs(car.speed) > 1.e-8) {
        Pose next = car.pose;
        next.centre = origin+car.pose.nose()*(car.speed*dt);
        Surface floor;
        if (!support(next, Ride+48, false, world, floor) || std::abs(floor.floorZ+Ride-origin.z)>35) {
            car.speed = 0;
            say(Advice::GroundEdge);
        } else {
            // Validate all three sweeps before moving. A wall after a kerb
            // must never strand the car one substep above the original floor.
            const double targetZ = floor.floorZ+Ride;
            const double high = std::max(targetZ, origin.z);
            Pose up = car.pose;
            up.centre.z = high;
            Pose across = next;
            across.centre.z = high;
            next.centre.z = targetZ;
            if ((high==origin.z || path(car.pose, up.centre, false, world)) &&
                path(up, across.centre, false, world) &&
                (high==targetZ || path(across, next.centre, false, world))) {
                car.pose = next;
                car.underneath = floor.pad;
            } else {
                car.speed = 0;
                say(Advice::Blocked);
            }
        }
    }
    const double cost = std::abs(car.speed)*(car.airborne() ? .00018 : .000095) +
                        (car.airborne() ? .16 : 0.) + std::max(0.,car.climb)*.00025;
    const bool charging = !car.airborne() && car.underneath && car.aligned && std::abs(car.speed)<Slow;
    car.charge = std::clamp(car.charge+(charging ? OnPadRate : -cost)*dt, 0., 100.);
    return event;
}

Decision Flight::drive(double seconds, Intent input, const Space& world) {
    if (!car.occupied() || pendingExit) return {};
    if (!std::isfinite(seconds) || seconds<0 || !input.valid()) {
        suspend();
        say(Advice::Input);
        return {};
    }
    input.throttle = std::clamp(input.throttle, -1., 1.);
    input.steer = std::clamp(input.steer, -1., 1.);
    input.lift = std::clamp(input.lift, -1., 1.);
    if (waitNeutral) {
        if (!input.neutral()) { say(Advice::Release); return {}; }
        lastExit = waitNeutral = false;
        car.braking = false;
        say(car.airborne() ? Advice::Fly : Advice::Drive, .4);
        return {};
    }
    const bool request = !lastExit && input.exit;
    lastExit = input.exit;
    const double dt = std::min(seconds, .125);
    hintTime -= dt;
    Surface ground;
    const double depth = car.pose.centre.z-bounds.min.z+.01;
    car.underneath = floorHit(world, car.pose.centre, depth, ground) ? ground.pad : NoPad;
    car.aligned = car.underneath && support(car.pose, depth, true, world, ground);
    if (hintTime <= 0) {
        hint = car.airborne() ? Advice::Fly : Advice::Drive;
        if (car.airborne() && car.underneath) hint = car.aligned ? Advice::OverPad : Advice::Align;
    }
    if (request) {
        Point spot;
        if (car.airborne()) say(Advice::AirExit, 2.);
        else if (std::abs(car.speed)>Slow) say(Advice::SlowDown, 1.5);
        else if (findExit(world, spot)) {
            pendingExit = true;
            return {Event::ExitReady, spot};
        } else say(Advice::Door, 1.5);
    }
    if (dt <= 0) return {};
    if (!path(car.pose, car.pose.centre, car.airborne(), world)) {
        car.speed = car.climb = 0;
        riseAssist = false;
        say(Advice::Clearance);
        return {};
    }
    const int steps = std::max(1, int(std::ceil(dt/StepLimit)));
    Event actual = Event::None;
    for (int i=0; i<steps; ++i) {
        const auto event = step(dt/steps, input, world);
        if (event != Event::None) actual = event;
        if (event == Event::TouchedDown) break;
    }
    car.spin = std::fmod(car.spin+(car.airborne() ? 980. : car.speed/(Rad*34.))*dt, 360.);
    car.yoke = approach(car.yoke, input.steer, dt*7.);
    return {actual, {}};
}

const char* Flight::message(Advice tip) {
    switch (tip) {
        case Advice::Board: return "Get in the Skylark";
        case Advice::Release: return "Let go of the controls to start.";
        case Advice::Drive: return "Tap Rise to take off. Hold it to fly higher.";
        case Advice::Fly: return "Fly over a lit pad. Hold Lower to land.";
        case Advice::OverPad: return "Over a pad. Hold Lower to land.";
        case Advice::Above: return "Something is above you. Move into the open.";
        case Advice::Blocked: return "Too close. Back up or turn away.";
        case Advice::Boundary: return "Edge of the flight area. Turn back.";
        case Advice::GroundEdge: return "Road ends here. Reverse or fly up.";
        case Advice::SlowDown: return "Brake until you stop.";
        case Advice::Align: return "Move over the middle of a lit pad.";
        case Advice::Landing: return "Keep holding Lower. The fans are folding.";
        case Advice::Landed: return "Landed! You can get out now.";
        case Advice::AirExit: return "Land on a lit pad before you get out.";
        case Advice::Door: return "Both doors need space. Park somewhere clear.";
        case Advice::Pause: return "Paused. Let go before you fly again.";
        case Advice::Input: return "Check the controls. Let go to continue.";
        case Advice::Clearance: return "Waiting for the way to clear.";
    }
    return "";
}

} // namespace fs05::skylark
