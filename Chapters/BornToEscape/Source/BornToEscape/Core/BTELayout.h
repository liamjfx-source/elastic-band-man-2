#pragma once
#include "BTETypes.h"
namespace bte {
// Metres measured from the Freedom Bridge road deck. The first and last
// frames of the voyage share the same berth, hull origin and water level
// as their full-detail destinations.
inline constexpr V cityMoor{24.503,9.917,-3.61}, islandMoor{.13,3.11,-1.451};
inline constexpr V coastOffset{154.,7.1,1.451};
inline constexpr double keelWater=-.461;
inline constexpr V firstStep{-.75,-8.45,3.61};
inline V origin(Room r){
    if(index(r)<=index(Room::Collector))return {16.*index(r),0,0};
    if(r==Room::Training)return {5.36,-3.11,-9.4};
    if(r==Room::Pursuit)return {177,0,10};
    if(r==Room::Bridge)return {222,0,0};
    if(r==Room::Crossing)return origin(Room::Bridge)+cityMoor;
    return origin(Room::Crossing)+coastOffset;
}
inline V origin(Set s){
    if(s==Set::Bridge)return origin(Room::Bridge);
    if(s==Set::Skyline)return {145,0,0};
    return {};
}
inline V spawn(Room r){
    if(r==Room::Chamber)return chamberSpawn;
    if(r==Room::Pursuit)return {.65,0,0};
    if(r==Room::Crossing)return {0,0,0};
    if(r==Room::Island)return {.36,0,0};
    return safeStart;
}
inline Lens worldLens(const Frame& f){
    V p=origin(f.set);return {p+f.lens.eye,p+f.lens.look,f.lens.fov};
}
}
