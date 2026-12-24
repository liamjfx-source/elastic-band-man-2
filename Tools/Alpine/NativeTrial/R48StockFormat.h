#pragma once

#include "RailMotion.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Only the little-endian reviewed 3091 derivative is accepted. Decode to
// owned storage, avoiding dependence on source alignment or TArray lifetime.
namespace R48StockFormat
{
struct Vertex
{
    float x,y,z;
    std::int16_t nx,ny,nz;
    std::uint16_t pad;
};
static_assert(sizeof(Vertex)==20 && sizeof(float)==4);

struct Section
{
    std::uint32_t part=0,paint=0,kind=0;
    std::vector<Vertex> points;
    std::vector<std::uint32_t> indices;
};

struct Data
{
    static constexpr std::uint32_t SectionCount=265,VertexCount=435142,FaceCount=329224,GlassCount=6272;
    static constexpr std::size_t Size=32+SectionCount*20+VertexCount*sizeof(Vertex)+FaceCount*12;
    std::vector<Section> sections;
    static bool bounded(float v,float limit)
    {
        std::uint32_t bits;
        std::memcpy(&bits,&v,4);
        return (bits&0x7f800000u)!=0x7f800000u && std::abs(v)<=limit;
    }
    bool decode(const void* input,std::size_t size)
    {
        sections.clear();
        if(!input || size!=Size)return false;
        const auto* p=static_cast<const std::uint8_t*>(input);
        const auto* end=p+size;
        const auto take=[&](void* dst,std::size_t bytes)
        {
            if(static_cast<std::size_t>(end-p)<bytes)return false;
            std::memcpy(dst,p,bytes);
            p+=bytes;
            return true;
        };
        constexpr std::uint32_t header[]={0x56383452u,1,3091,EBMRailMotion::Parts,
                                          SectionCount,VertexCount,FaceCount,GlassCount};
        if(std::memcmp(p,header,sizeof(header)))return false;
        p+=sizeof(header);
        std::vector<Section> candidate;
        candidate.reserve(SectionCount);
        std::uint32_t vertices=0,faces=0,glass=0;
        std::array<std::uint32_t,EBMRailMotion::Parts> bins{};
        std::uint64_t last=0;
        for(std::uint32_t i=0;i<SectionCount;++i)
        {
            std::uint32_t fields[5];
            if(!take(fields,sizeof(fields)))return false;
            const auto part=fields[0],paint=fields[1],kind=fields[2],n=fields[3],f=fields[4];
            if(part>=bins.size() || paint>0xffffffu || kind>2 || n<3 || n>VertexCount-vertices ||
               !f || f>FaceCount-faces)return false;
            const auto key=(std::uint64_t(part)<<32)+(std::uint64_t(paint)<<8)+kind;
            if(i && key<=last)return false;
            last=key;
            vertices+=n;
            faces+=f;
            bins[part]+=f;
            if(kind==1)glass+=f;
            Section sec;
            sec.part=part;sec.paint=paint;sec.kind=kind;
            sec.points.resize(n);
            sec.indices.resize(3*f);
            if(!take(sec.points.data(),n*sizeof(Vertex)) ||
               !take(sec.indices.data(),sec.indices.size()*sizeof(std::uint32_t)))return false;
            for(const auto& v:sec.points)
            {
                if(v.pad || !bounded(v.x,1730.01f) || !bounded(v.y,132.51f) ||
                   !bounded(v.z,370.f))return false;
                const auto m=std::int64_t(v.nx)*v.nx+std::int64_t(v.ny)*v.ny+std::int64_t(v.nz)*v.nz;
                if(m<1073000000 || m>1073500000)return false;
                if((part<7 && v.z<24.4f) || (part>=21 && (v.z<-.01f || v.z>130.01f)))return false;
                if(part>=10 && part<21 && (std::abs(v.x)>39.f || std::abs(v.z)>39.f))return false;
            }
            for(std::uint32_t j=0;j<3*f;j+=3)
            {
                const auto a=sec.indices[j],b=sec.indices[j+1],c=sec.indices[j+2];
                if(a>=n || b>=n || c>=n || a==b || b==c || c==a)return false;
            }
            candidate.emplace_back(std::move(sec));
        }
        constexpr std::array<std::uint32_t,EBMRailMotion::Parts> expected={
            114704,114704,1376,1376,1376,1376,1960,10712,10712,9824,
            4204,4204,4204,4204,4204,4204,3336,3336,3336,3336,3336,
            3200,3200,3200,3200,3200,3200};
        if(p!=end || vertices!=VertexCount || faces!=FaceCount || glass!=GlassCount || bins!=expected)return false;
        sections.swap(candidate);
        return true;
    }
};
} // namespace R48StockFormat
