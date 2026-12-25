#include "R48SurfaceFormat.h"
#include "RailData.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <utility>

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream stream(argv[1],std::ios::binary);
    std::vector<char> buffer{std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
    R48Surface::Data data;
    const auto open=[&]{return data.decode(buffer.data(),buffer.size());};
    assert(open());
    std::map<std::pair<int,int>,int> surface;
    std::map<std::pair<unsigned,unsigned>,int> edges;
    for(const auto& p:data.vertices)
    {
        assert(surface.emplace(std::make_pair(p.x,p.y),p.z).second);
    }
    for(const auto& t:data.faces)
    {
        ++edges[std::minmax(t.i,t.j)];
        ++edges[std::minmax(t.j,t.k)];
        ++edges[std::minmax(t.i,t.k)];
    }
    std::size_t boundary=0;
    for(const auto& record:edges)
    {
        if(record.second==2) continue;
        assert(record.second==1);
        const auto& a=data.vertices[record.first.first];
        const auto& b=data.vertices[record.first.second];
        assert((a.x==b.x && std::abs(a.x)==1008000) || (a.y==b.y && std::abs(a.y)==1008000));
        ++boundary;
    }
    assert(surface.size()+data.faces.size()==edges.size()+1);
    // Both ramp sides and the entire central formation have all four 5 m
    // vertices in the trial mesh. The following evaluates both diagonals.
    auto compare=[&](EBMAlpine::Position p,bool ramp)
    {
        const int x=static_cast<int>(std::floor(p.x/500.))*500;
        const int y=static_cast<int>(std::floor(p.y/500.))*500;
        const double u=(p.x-x)/500.,v=(p.y-y)/500.;
        const double a=surface.at({x,y}), b=surface.at({x+500,y});
        const double c=surface.at({x,y+500}), d=surface.at({x+500,y+500});
        const double h0=u+v<=1.?a*(1-u-v)+b*u+c*v:d*(u+v-1)+b*(1-v)+c*(1-u);
        const double h1=u>v?a*(1-u)+b*(u-v)+d*v:a*(1-v)+c*(v-u)+d*u;
        for (double z:{h0,h1})
        {
            if (ramp) assert(std::abs(p.z-z)<5.);
            else assert(p.z-z>40.);
        }
    };
    const auto route=EBMRailData::makeLine();
    assert(route.ready);
    for(double d=route.stop[0];d<=route.stop[5];d+=25.)
    {
        const auto pose=route.centre(d);
        for(double offset:{-200.,0.,200.}) compare(pose.platform(0.,offset,0.),false);
    }
    for (int j=0;j<6;++j)
        for(int dx=1110;dx<=1350;dx+=10)
            compare(route.station(j).platform(dx,1880.,-58.),true);

    const auto faces=data.faces.size();
    assert(!data.decode(nullptr,buffer.size()));
    assert(!data.decode(buffer.data(),buffer.size()-1));
    for(std::size_t off:{std::size_t(0),std::size_t(4),std::size_t(8),std::size_t(12),std::size_t(16),
                         buffer.size()-16,buffer.size()-4})
    {
        char scratch[4];std::memcpy(scratch,buffer.data()+off,4);
        std::memset(buffer.data()+off,255,4);
        assert(!open());
        std::memcpy(buffer.data()+off,scratch,4);
    }
    assert(open());
    std::cout<<"R48 terrain | "<<surface.size()<<" vertices, "<<faces<<" faces, "
             <<boundary<<" outer edges, no interior openings, both diagonal tests passed\n";
}
