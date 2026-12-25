#pragma once
#include "R48Canopy.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace R48Forest
{
struct Stem
{
    std::int32_t east,south,ground;
    std::uint16_t height,radius,yaw,variant;
};

static_assert(sizeof(Stem)==20);
struct Stand
{
    static constexpr std::size_t Count=13313;
    std::vector<Stem> rows;
    bool decode(const void* source,std::size_t bytes)
    {
        rows.clear();
        constexpr std::uint32_t header[4]={0x46383452u,1u,Count,R48Canopy::Variants};
        if(!source || bytes!=sizeof(header)+Count*sizeof(Stem) ||
           std::memcmp(source,header,sizeof(header)))return false;
        std::vector<Stem> candidate(Count);
        std::memcpy(candidate.data(),static_cast<const std::uint8_t*>(source)+sizeof(header),
                    Count*sizeof(Stem));
        std::uint32_t present=0;
        const Stem* previous=nullptr;
        for(const auto& t:candidate)
        {
            if(t.east < -94000 || t.east > 92000 || t.south < -186000 || t.south > 33000 ||
               t.ground < -117000 || t.ground > -53500 || t.height<470 || t.height>1900 ||
               t.radius<94 || t.radius>289 || t.yaw>=36000 || t.variant>=R48Canopy::Variants)
                return false;
            if(previous && (t.variant<previous->variant ||
                (t.variant==previous->variant && (t.east<previous->east ||
                (t.east==previous->east && t.south<=previous->south)))))return false;
            present|=1u<<t.variant;
            previous=&t;
        }
        if(present!=(1u<<R48Canopy::Variants)-1u)return false;
        rows.swap(candidate);
        return true;
    }
};
} // namespace R48Forest
