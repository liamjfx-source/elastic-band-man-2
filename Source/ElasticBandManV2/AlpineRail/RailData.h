#pragma once

#include "AlpineRun.h"
#include "RailInfrastructure.h"
#include <iterator>

namespace EBMRailData
{
#include "RailProfile.inl"

inline EBMAlpine::Line makeLine()
{
    EBMAlpine::Line line;
    std::vector<EBMAlpine::Position> points;
    points.reserve(std::size(Samples));
    for (const auto& p:Samples) points.push_back({p.x,p.y,p.z});
    line.assign(points,PlatformIndex);
    return line;
}

inline std::vector<EBMInfra::Box> buildStructures()
{
    return EBMInfra::build({std::begin(Samples),std::end(Samples)},
                           {PlatformIndex.begin(),PlatformIndex.end()});
}
} // namespace EBMRailData
