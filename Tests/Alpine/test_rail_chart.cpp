#include "R48Chart.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>

using namespace R48Chart;
int main(int argc,char** argv)
{
    assert(argc==2 || argc==3);
    std::ifstream f(argv[1],std::ios::binary);
    std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};
    R48Surface::Data mesh;
    assert(mesh.decode(data.data(),data.size()));
    Raster image;
    std::vector<float> z;
    auto survey=EBMRailData::makeLine();
    assert(!heights({},z) && !rail(survey,image));
    if(!heights(mesh,z))
    {
        int missing=0;
        for(std::size_t i=0;i<z.size();++i)if(z[i]<400.f || z[i]>5200.f)
        {
            if(missing<5)std::fprintf(stderr,"Bad point %d, %d, z %.3f\n",static_cast<int>(i)%Pixels,static_cast<int>(i)/Pixels,z[i]);
            ++missing;
        }
        std::fprintf(stderr,"Missing %d\n",missing);
        return 1;
    }
    smooth(z);
    hillshade(z,image);
    assert(!rail({},image));
    assert(rail(survey,image));
    for(auto value:image)assert((value>>24)==255u);
    int count=0;
    for(double d=survey.stop[0];d<survey.stop[5];d+=25.)
    {
        const auto at=survey.at(d);
        const auto p=pixel(at);
        assert(p.x>40. && p.y>40. && p.x<Pixels-40. && p.y<Pixels-40.);
        assert(std::abs(Left+p.x*Scale-at.x)<.001 && std::abs(Top+p.y*Scale-at.y)<.001);
        const auto px=image[index(static_cast<int>(p.x),static_cast<int>(p.y))];
        assert(px==0xfff85a27u || px==0xff19313au);
        ++count;
    }
    auto outside=survey;
    outside.vertices[120].x=Left;
    assert(!rail(outside,image));
    assert(render(mesh,survey,image));
    if(argc==3)
    {
        std::ofstream file(argv[2],std::ios::binary);
        file<<"P6\n"<<Pixels<<" "<<Pixels<<"\n255\n";
        for(auto c:image)
        {
            file.put(static_cast<char>((c>>16)&255u));
            file.put(static_cast<char>((c>>8)&255u));
            file.put(static_cast<char>(c&255u));
        }
        assert(file.good());
    }
    std::printf("PASS %d sub-metre curve positions, %d terrain pixels.\n",count,Pixels*Pixels);
}
