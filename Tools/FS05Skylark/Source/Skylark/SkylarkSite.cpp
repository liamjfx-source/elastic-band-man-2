#include "SkylarkSite.h"
#include <cmath>
#include <algorithm>

namespace fs05::skylark {
namespace {
double dot2(Point a, Point b) { return a.x*b.x + a.y*b.y; }
double extent(const Bay& bay, Point axis) {
    const auto pose=bay.parked();
    return std::abs(dot2(pose.nose(),axis))*bay.halfLength +
           std::abs(dot2(pose.right(),axis))*bay.halfWidth;
}
}

Pose Bay::parked() const { return {floor+Point{0,0,Ride},heading}; }

bool Bay::fits(const Box& district) const {
    if (!parked().valid() || !std::isfinite(halfLength) || !std::isfinite(halfWidth) ||
        halfLength<HalfLength || halfWidth<FanWidth || !district.holds(parked(),FanWidth)) return false;
    const auto dx=extent(*this,{1,0,0}), dy=extent(*this,{0,1,0});
    return floor.x-dx>=district.min.x && floor.x+dx<=district.max.x &&
           floor.y-dy>=district.min.y && floor.y+dy<=district.max.y &&
           floor.z>=district.min.z && floor.z+Ride+High+350<=district.max.z;
}

bool Bay::contains(Point hit) const {
    const auto d=hit-floor;
    const auto p=parked();
    return hit.valid() && p.valid() && std::abs(d.z)<=18. &&
           std::abs(dot2(d,p.nose()))<=halfLength && std::abs(dot2(d,p.right()))<=halfWidth;
}

bool Bay::intersects(const Bay& other) const {
    // Pads stacked on different decks are allowed. Probe their overhead
    // clearance separately against real collision before enabling a site.
    if (std::abs(floor.z-other.floor.z)>36.) return false;
    const auto a=parked(), b=other.parked();
    for (const auto axis : {a.nose(),a.right(),b.nose(),b.right()}) {
        if (std::abs(dot2(other.floor-floor,axis))>extent(*this,axis)+extent(other,axis)) return false;
    }
    return true;
}

SiteFault validate(const Box& district, std::span<const Bay> bays) {
    if (!district.valid()) return SiteFault::District;
    if (bays.size()<3 || bays.size()>32) return SiteFault::Count;
    int cars=0;
    for (std::size_t i=0;i<bays.size();++i) {
        const auto& bay=bays[i];
        if (!bay.fits(district)) return SiteFault::Extent;
        for (std::size_t j=0;j<i;++j) if (bay.intersects(bays[j])) return SiteFault::Overlap;
        if (bay.car) ++cars;
    }
    if (cars<2) return SiteFault::Fleet;
    for (const auto& origin:bays) if (origin.car) {
        const bool destination=std::any_of(bays.begin(),bays.end(),[&](const Bay& bay) {
            return !bay.car && std::abs(bay.floor.z-origin.floor.z)>=350 &&
                   (bay.floor-origin.floor).flat()>HalfLength*2.;
        });
        if (!destination) return SiteFault::Destination;
    }
    return SiteFault::Ok;
}

Beacon bearing(Pose here, Point floor) {
    if (!here.valid() || !floor.valid()) return {};
    auto d=floor-here.centre;
    const double turn=std::atan2(dot2(d,here.right()),dot2(d,here.nose()))*57.29577951308232;
    return {d.flat(),d.z+Ride,turn};
}

const char* Beacon::direction() const {
    if (range<100.) return "Here";
    if (std::abs(turn)<14.) return "Ahead";
    if (std::abs(turn)>153.) return "Behind";
    return turn>0 ? "Right" : "Left";
}

void WalkGuide::offer(Pose walker, const Motion& parked) {
    if (!walker.valid() || parked.occupied() || !parked.pose.valid()) return;
    const auto at=parked.pose.centre;
    if (std::abs(at.z-walker.centre.z)>260.) return;
    const auto hint=bearing(walker,at-Point{0,0,Ride});
    if (hint.range>45000. || (found && hint.range>=arrow.range)) return;
    arrow=hint;
    found=true;
    car=at;
}

Approach approachPad(const Motion& car, const Bay& destination, Intent command, bool missed) {
    Approach result{command};
    if (!car.airborne() || !car.pose.valid() || !destination.parked().valid() ||
        !std::isfinite(car.speed) || !command.valid() || car.speed<0. ||
        command.throttle<=.1 || command.lift>.1 || std::abs(command.steer)>.12 ||
        command.brake || command.exit) return result;
    const auto delta=destination.parked().centre-car.pose.centre;
    const double ahead=dot2(delta,car.pose.nose());
    const double across=std::abs(dot2(delta,car.pose.right()));
    const double safe=std::min(destination.halfLength,destination.halfWidth)-
                      std::hypot(HalfLength,FanWidth);
    // Far enough out to allow a second to read the cue, then stop under the
    // real brake limit. Keep the final decision with the actual floor probes.
    const double stop=car.speed*car.speed/(2.*Braking);
    if (missed && command.lift<-.1) {
        result.helping=result.missed=true;
        result.command.lift=0.;
        result.command.brake=true;
        return result;
    }
    if (!std::isfinite(safe) || safe<85. || delta.z>0. || ahead<0. ||
        across>std::min(safe*.42,108.) ||
        ahead>std::max(2600.,stop+car.speed*1.25+1200.)) return result;
    result.cue=ahead>safe*.5;
    if (command.lift>=-.1) return result;
    if (stop>ahead+safe*.62) {
        result.helping=result.missed=true;
        result.command.lift=0.;
        result.command.brake=true;
        return result;
    }
    if (!result.cue) return result;
    result.helping=true;
    // Do not dive into the side of a tower. Decelerate while level until
    // the projected footprint is inside the deck. Never queue a command.
    result.command.lift=0.;
    const double runway=std::max(0.,ahead-std::min(60.,safe*.25));
    result.command.approachLimit=std::min(command.approachLimit,
        std::max(110.,std::sqrt(2.*Braking*.72*runway)));
    return result;
}

} // namespace fs05::skylark
