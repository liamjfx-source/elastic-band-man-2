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

// Direct a child on foot to a parked car at their own walking height. The
// marker is a direction, never a claim about door or route clearance.
struct WalkGuide {
    Beacon arrow{};
    Point car{};
    bool found = false;
    void offer(Pose walker, const Motion& parked);
};

// Only a held approach command can change the pilot's input. The assistant
// never sets a heading, supplies throttle or changes the vehicle position.
struct Approach {
    Intent command;
    bool cue=false;
    bool helping=false;
    bool missed=false;
};
// A missed approach brakes to a hover only while both inputs remain held.
Approach approachPad(const Motion& car, const Bay& destination, Intent command, bool missed=false);

} // namespace fs05::skylark
