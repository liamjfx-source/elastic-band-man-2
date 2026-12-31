#pragma once
#include "SkylarkFlight.h"
#include <span>

namespace fs05::skylark {

// A survey constrains an actual static floor hit. Never invent a floor when
// the associated component or instance has moved, unloaded or disappeared.
struct Bay {
    Point floor{};
    double heading = 0, halfLength = 0, halfWidth = 0;
    bool car = false;

    Pose parked() const;
    bool fits(const Box& district) const;
    bool contains(Point hit) const;
    bool intersects(const Bay& other) const;
};

enum class SiteFault : std::uint8_t {
    Ok, District, Count, Extent, Overlap, Fleet, Destination
};

SiteFault validate(const Box& district, std::span<const Bay> bays);

struct Beacon {
    double range = 0;       // horizontal cm
    double vertical = 0;    // touchdown centre relative to the car
    double turn = 0;        // signed degrees relative to the nose
    const char* direction() const;
};

Beacon bearing(Pose here, Point floor);

} // namespace fs05::skylark
