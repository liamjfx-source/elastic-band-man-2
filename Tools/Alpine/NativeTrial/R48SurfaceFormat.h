#pragma once
// Bounds-checked little-endian trial terrain. Standalone Win64 and UE use
// exactly this decoder. The external SHA-256 manifest binds it to the route.
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <vector>

namespace R48Surface
{
struct Vertex {std::int32_t x,y,z; std::int16_t nx,ny,nz; std::uint16_t band;};
struct Face {std::uint32_t i,j,k,band;};
static_assert(sizeof(Vertex)==20 && sizeof(Face)==16,"R48 requires the fixed-width survey layout");
struct Data
{
    static constexpr std::uint32_t Bands=10;
    std::vector<Vertex> vertices;
    std::vector<Face> faces;
    bool decode(const void* source, std::size_t size)
    {
        vertices.clear(); faces.clear();
        if (!source || size<16) return false;
        std::uint32_t parts[4]={};
        std::memcpy(parts,source,sizeof(parts));
        if (parts[0]!=0x47383452u || parts[1]!=1u || parts[2]<3 || parts[2]>500000 ||
            !parts[3] || parts[3]>1000000) return false;
        const std::size_t bytes=parts[2]*sizeof(Vertex);
        if (size!=16+bytes+parts[3]*sizeof(Face)) return false;
        const auto* buf=static_cast<const std::uint8_t*>(source)+16;
        std::vector<Vertex> proposed(parts[2]);
        std::memcpy(proposed.data(),buf,bytes);
        for (const auto& v:proposed)
        {
            if (v.x < -1008000 || v.x > 1008000 || v.y < -1008000 || v.y > 1008000 ||
                v.x%500 || v.y%500 || v.z < -235000 || v.z > 235000 || v.nz<=0 || v.band>=Bands) return false;
            const auto m=std::int64_t(v.nx)*v.nx+std::int64_t(v.ny)*v.ny+std::int64_t(v.nz)*v.nz;
            if (m<1073000000 || m>1073500000) return false;
        }
        std::vector<Face> tri(parts[3]);
        std::memcpy(tri.data(),buf+bytes,tri.size()*sizeof(Face));
        std::int64_t area=0;
        for (const auto& t:tri)
        {
            if (t.i>=parts[2] || t.j>=parts[2] || t.k>=parts[2] || t.band>=Bands) return false;
            const auto& a=proposed[t.i];
            const auto& b=proposed[t.j];
            const auto& c=proposed[t.k];
            const auto twice=std::int64_t(b.y-a.y)*(c.x-a.x)-std::int64_t(c.y-a.y)*(b.x-a.x);
            if (twice<=0 || twice>256000000) return false;
            area+=twice;
        }
        if (area!=2LL*2016000LL*2016000LL) return false;
        vertices.swap(proposed); faces.swap(tri);
        return true;
    }
};
} // namespace R48Surface
