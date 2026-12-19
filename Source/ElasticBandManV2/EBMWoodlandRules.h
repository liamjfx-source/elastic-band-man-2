#pragma once
#include <array>
#include <cmath>
#include <string_view>

// Shared, engine-independent runtime binding contract for Woodland schema v2.
namespace EBMWoodland {
enum class Kind { Tent, Tree, Rock, Scrap, Sawmill, Workbench, Shop, Hospital, Enemy };
struct Binding { const char* Id; const char* Role; Kind Type; int Quantity; };
inline constexpr std::array<Binding, 12> Bindings{{
    {"station.tent", "station_use", Kind::Tent, 0},
    {"station.sawmill", "station_use", Kind::Sawmill, 0},
    {"station.workbench", "station_use", Kind::Workbench, 0},
    {"station.shop", "station_use", Kind::Shop, 0},
    {"station.clinic", "station_use", Kind::Hospital, 0},
    {"resource.log_a", "resource", Kind::Tree, 1},
    {"resource.log_b", "resource", Kind::Tree, 1},
    {"resource.stone_a", "resource", Kind::Rock, 1},
    {"resource.scrap_a", "resource", Kind::Scrap, 1},
    {"resource.scrap_b", "resource", Kind::Scrap, 1},
    {"resource.scrap_c", "resource", Kind::Scrap, 1},
    {"encounter.spawn", "encounter_spawn", Kind::Enemy, 0},
}};
inline constexpr const char* RecoveryId="hospital.recovery";
inline constexpr const char* StartId="player.start";
inline constexpr double LeashCm=1000.0;
constexpr bool UniqueIds() {
    for (std::size_t i=0;i<Bindings.size();++i) {
        const std::string_view id=Bindings[i].Id;
        if (id.empty() || id==RecoveryId || id==StartId) return false;
        for (std::size_t j=i+1;j<Bindings.size();++j) if (id==Bindings[j].Id) return false;
    }
    return true;
}
static_assert(UniqueIds(), "Woodland marker IDs must be unique");
inline bool WithinLeash(double dx,double dy,double radius) {
    return std::isfinite(dx)&&std::isfinite(dy)&&std::isfinite(radius)&&radius>0
        && std::hypot(dx,dy)<=radius;
}
}
