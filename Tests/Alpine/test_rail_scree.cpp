#include "R48Scree.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <utility>

int main(int argc,char** argv)
{
    assert(argc==2 || argc==3);
    std::ifstream input(argv[1],std::ios::binary);
    assert(input);
    std::vector<unsigned char> bytes(std::istreambuf_iterator<char>{input},{});
    R48Surface::Data ground;
    assert(ground.decode(bytes.data(),bytes.size()));
    assert(ground.vertices.size()==249966 && ground.faces.size()==498922);
    std::ofstream proof;
    if(argc==3){proof.open(argv[2],std::ios::binary);assert(proof);}
    std::set<unsigned> colours;
    std::vector<unsigned> original(ground.vertices.size(),0u);
    std::size_t changes=0;
    for(const auto& v:ground.vertices)
    {
        const auto result=R48Scree::evaluate(v);
        unsigned rgb=0u;
        for(double c:{result.red,result.green,result.blue})
        {
            assert(std::isfinite(c) && c>=50.0 && c<=249.);
            const auto b=static_cast<unsigned char>(std::round(c));
            rgb=(rgb<<8)|b;
            if(proof.is_open())proof.put(static_cast<char>(b));
        }
        colours.insert(rgb);
    }
    for(const auto& f:ground.faces)
    {
        for(auto id:{f.i,f.j,f.k})
        {
            const auto band=1u<<f.band;
            if(original[id] && !(original[id]&band))++changes;
            original[id]|=band;
        }
    }
    std::size_t split=0;
    for(auto band:original)if(band&(band-1))++split;
    assert(changes>=split && split>10000 && colours.size()>8000);
    if(proof.is_open()){proof.flush();assert(proof.good());}
    // Fixed probes give snow on a high ledge, rock on a cliff and a meadow
    // in the valley. Crossing a source band alone must never introduce a seam.
    R48Surface::Vertex v{0,0,90000,0,0,32760,0};
    const auto alpine=R48Scree::evaluate(v);
    assert(alpine.blue>210. && alpine.blue>alpine.red);
    v.band=9;
    const auto same=R48Scree::evaluate(v);
    assert(same.red==alpine.red && same.green==alpine.green && same.blue==alpine.blue);
    v.nz=11000;v.nx=30860;
    const auto cliff=R48Scree::evaluate(v);
    assert(cliff.blue<145. && cliff.red>cliff.blue);
    v.z=-115000;v.nz=32760;v.nx=0;
    const auto valley=R48Scree::evaluate(v);
    assert(valley.green>valley.red && valley.green>valley.blue);
    std::cout<<ground.vertices.size()<<" shared vertex shades, "<<colours.size()
             <<" distinct RGB values, "<<split<<" former multi-band vertices. Terrain checks passed.\n";
}
