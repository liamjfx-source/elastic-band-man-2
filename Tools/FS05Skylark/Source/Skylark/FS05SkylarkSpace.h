#pragma once
#include "FS05Skylark.h"
#include "SkylarkSite.h"

class AActor;
class UWorld;

namespace FS05SkyRuntime
{
using namespace fs05::skylark;

inline FVector Vector(Point P) { return FVector(P.x,P.y,P.z); }
inline Point Position(const FVector& V) { return {V.X,V.Y,V.Z}; }
inline Pad Key(int32 Index) { return static_cast<Pad>(Index+1); }

struct FSurvey
{
    Box Region{};
    TArray<Bay> Bays;
    TArray<FFS05SkyPad> Pads;
    TArray<FFS05SkySurface> Roads;
    FFS05SkyHooks Hooks;

    bool Load(const FFS05SkySite& Site, UWorld& World, FFS05SkyHooks Delegates);
    bool Intact(UWorld& World) const;
};

// Short-lived query context. Never retained across ticks, world transitions
// or changes in possession. Actor and driver are never a permissible floor.
struct FSpace final : public Space
{
    const FSurvey& Map;
    UWorld& World;
    const ACharacter& Hero;
    const AActor* Vehicle;
    bool bIgnoreDriver;

    FSpace(const FSurvey& Survey, UWorld& Level, const ACharacter& Driver,
           const AActor* Car, bool bSeated = true)
        : Map(Survey), World(Level), Hero(Driver), Vehicle(Car), bIgnoreDriver(bSeated) {}

    bool clear(Pose From, Point To, double Width, double Margin) const override;
    bool floor(Point From, double Depth, Surface& Hit) const override;
    bool line(Point From, Point To) const override;
    bool door(Point From, Point To, double Radius, double HalfHeight) const override;
    bool SafePoint(const FTransform& Where) const;
};
} // namespace FS05SkyRuntime
