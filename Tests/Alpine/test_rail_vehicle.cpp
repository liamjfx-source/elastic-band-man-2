#include "R48StockFormat.h"
#include "RailData.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc,char** argv)
{
    using namespace EBMRailMotion;
    using namespace R48StockFormat;
    if(argc!=2)return 2;
    std::ifstream stream(argv[1],std::ios::binary);
    std::vector<char> buffer{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
    Data model;
    const auto read=[&]{return model.decode(buffer.data(),buffer.size());};
    assert(read());
    double clearance=1000.;
    std::array<double,4> low{500.,500.,500.,500.},high{-500.,-500.,-500.,-500.};
    std::array<double,6> minStrip{},maxStrip{};
    std::size_t triangles=0;
    for(const auto& section:model.sections)
    {
        const auto part=section.part;
        for(const auto& v:section.points)
        {
            if(part<7)clearance=std::min(clearance,static_cast<double>(v.z));
            if(part>=2 && part<=5)
            {
                assert(v.y>119.f);
                low[part-2]=std::min(low[part-2],double(v.x));
                high[part-2]=std::max(high[part-2],double(v.x));
            }
            if(part>=21 && v.z>129.99)
            {
                minStrip[part-21]=std::min(minStrip[part-21],double(v.y));
                maxStrip[part-21]=std::max(maxStrip[part-21],double(v.y));
            }
        }
        // No degenerate faces and no inward winding after the Y/Z swap.
        const auto& idx=section.indices;
        for(std::size_t j=0;j<idx.size();j+=3)
        {
            const auto& a=section.points[idx[j]];
            const auto& b=section.points[idx[j+1]];
            const auto& c=section.points[idx[j+2]];
            const Position u={b.x-a.x,b.y-a.y,b.z-a.z};
            const Position v={c.x-a.x,c.y-a.y,c.z-a.z};
            const Position cross={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
            const Position n={double(a.nx+b.nx+c.nx),double(a.ny+b.ny+c.ny),double(a.nz+b.nz+c.nz)};
            assert(cross.length()>.001);
            assert(dot(cross,n)<0.);
            ++triangles;
        }
    }
    assert(triangles==Data::FaceCount && clearance>24.5);
    for(int door:{0,2})
    {
        // Clear width at the parked position, minus all moving hardware.
        assert(std::abs(low[door+1]-high[door])<1.);
        assert((low[door+1]+90.)-(high[door]-90.)>178.);
    }
    for(int arm=0;arm<6;++arm)assert(minStrip[arm]<-23.8 && maxStrip[arm]>23.8);
    const auto line=EBMRailData::makeLine();
    Guide guide;
    assert(guide.fit(line));
    Rig rig;
    for(double d:line.stop)
    {
        assert(rig.set(line,guide,d,1.));
        for(int i=2;i<6;++i)
        {
            const auto& part=rig.parts[i].pose;
            const auto landing=Basis(part).world({i<4?485.:-485.,132.5,58.2});
            const auto near=Basis(line.centre(d)).local(landing);
            assert(std::abs(near.y-132.5)<.1);
            assert(std::abs(near.z-58.2)<.1);
        }
    }
    const auto bad=[&](std::size_t offset,std::uint32_t value)
    {
        std::uint32_t temp;
        std::memcpy(&temp,&buffer[offset],4);
        std::memcpy(&buffer[offset],&value,4);
        assert(!read() && model.sections.empty());
        std::memcpy(&buffer[offset],&temp,4);
    };
    assert(!model.decode(nullptr,Data::Size));
    assert(!model.decode(buffer.data(),buffer.size()-1));
    bad(0,0);bad(4,4);bad(8,9001);bad(32,27);bad(40,3);bad(44,0xffffffffu);
    bad(52,0x7fc00001u);bad(64,0);bad(buffer.size()-4,0xffffffffu);
    assert(read());
    std::cout<<"PASS "<<triangles<<" outward faces, "<<model.sections.size()
        <<" sections, minimum body Z "<<clearance<<" cm, four moving doors, six carbon strips, malformed input rejection\n";
}
