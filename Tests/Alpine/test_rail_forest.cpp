#include "R48ForestFormat.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <tuple>

using namespace R48Canopy;
using namespace R48Forest;

namespace
{
using Position=std::tuple<double,double,double>;
using Edge=std::pair<Position,Position>;

double length2(Point a,Point b,Point c)
{
    const double x1=b.x-a.x,y1=b.y-a.y,z1=b.z-a.z;
    const double x2=c.x-a.x,y2=c.y-a.y,z2=c.z-a.z;
    const double i=y1*z2-y2*z1,j=z1*x2-z2*x1,k=x1*y2-y1*x2;
    return i*i+j*j+k*k;
}

Position key(Point p) {return {p.x,p.y,p.z};}

void checkShape(int id,std::ofstream& out,bool fine)
{
    Shape model;
    model.create(id,fine);
    if(fine)assert(model.faces.size()>=3000 && model.faces.size()<=5500);
    else assert(model.faces.size()>=550 && model.faces.size()<=1350);
    int used=0;
    double lowest=1000.,tallest=0.,leaves=1000.,span=0.;
    std::map<Edge,int> edge;
    auto count=[&](Point p,Point q)
    {
        const auto a=key(p),b=key(q);
        if(a<b)++edge[{a,b}];else --edge[{b,a}];
    };
    for(const auto& f:model.faces)
    {
        assert(length2(f.a,f.b,f.c)>1.e-6 && f.tone>=0 && f.tone<Tones);
        used|=1<<f.tone;
        count(f.a,f.b); count(f.b,f.c); count(f.c,f.a);
        if(out.is_open())out<<(id+(fine?Variants:0))<<'\t'<<Palette[id][f.tone];
        for(const auto p:{f.a,f.b,f.c})
        {
            assert(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z));
            span=std::max(span,std::hypot(p.x,p.y));
            lowest=std::min(lowest,p.z);
            if(f.tone)leaves=std::min(leaves,p.z);
            tallest=std::max(tallest,p.z);
            if(out.is_open())out<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z;
        }
        if(out.is_open())out<<'\n';
    }
    assert(span<=100. && span>=74.);
    const double Clearance[]={284.,298.,301.,300.,293.,279.};
    assert(leaves>=Clearance[id]);
    if(fine)assert(used==14 && lowest>158. && tallest<1000.);
    else assert(used==15 && lowest==-115. && tallest==1000. && leaves>190.);
    for(const auto& e:edge)assert(e.second==0);
    std::cout<<(fine?"tips ":"variant ")<<id<<", "<<model.faces.size()<<" faces, radius "<<span<<", skirt "<<leaves<<'\n';
}
} // namespace

int main(int argc,char** argv)
{
    assert(argc==2 || argc==3);
    std::ifstream input(argv[1],std::ios::binary);
    assert(input);
    std::vector<unsigned char> bytes(std::istreambuf_iterator<char>{input},{});
    std::ofstream out;
    if(argc>2){out.open(argv[2]);assert(out);out<<std::fixed<<std::setprecision(5);}
    Stand trees;
    assert(trees.decode(bytes.data(),bytes.size()));
    assert(trees.rows.size()==Stand::Count);
    for(bool fine:{false,true})for(int id=0;id<Variants;++id)checkShape(id,out,fine);
    Shape invalid;
    invalid.create(-1);assert(invalid.faces.empty());
    invalid.create(Variants);assert(invalid.faces.empty());
    assert(!trees.decode(nullptr,bytes.size()) && trees.rows.empty());
    assert(!trees.decode(bytes.data(),bytes.size()-1));
    assert(!trees.decode(bytes.data(),bytes.size()+1));
    for(const auto i:{0,4,8,12,19,23,27,29,31,33,35})
    {
        auto trial=bytes;
        if(i==33)trial[i]=0xff;else trial[i]^=0x80;
        assert(!trees.decode(trial.data(),trial.size()) && trees.rows.empty());
    }
    std::copy_n(bytes.begin()+16,sizeof(Stem),bytes.begin()+16+sizeof(Stem));
    assert(!trees.decode(bytes.data(),bytes.size()));
    std::cout<<Stand::Count<<" positions, bounded reader and all silhouettes passed\n";
}
