#include "../../Source/ElasticBandManV2/RegionAtlas/RegionAtlasView.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace EBMRegionAtlas;
int main(){
    constexpr Rect w{-351955.,-547939.,407156.,766004.};
    std::size_t samples=0;
    for(int width: {320,390,640,1024,1920}){
        for(int height: {240,568,768,1080,1600}){
            Rect screen{12.,30.,static_cast<double>(width)-12.,static_cast<double>(height)-22.};
            View v;
            assert(v.fit(w,screen));
            for(int ix=0;ix<=20;++ix) for(int iy=0;iy<=20;++iy){
                Point p{w.left+w.width()*ix/20.,w.top+w.height()*iy/20.};
                const auto q=v.project(p),r=v.unproject(q);
                assert(q.x>=screen.left-1e-9&&q.x<=screen.right+1e-9);
                assert(q.y>=screen.top-1e-9&&q.y<=screen.bottom+1e-9);
                assert(std::abs(p.x-r.x)<1e-7&&std::abs(p.y-r.y)<1e-7);
                ++samples;
            }
            auto ctr=screen.center();
            assert(v.zoom(ctr,5.));
            Point player{-2959.,-253989.};
            assert(v.me(player)); assert(v.visible(player));
            const std::vector<Marker> m{{player,Status::TrialRail},
                 {{356794.,-221900.},Status::Reference}};
            const auto r=pin(v,v.project(player),m);
            assert(r&&*r==0);
            assert(!pin(v,{screen.left-20.,screen.top-20.},m));
            assert(!pin(v,v.project(player),{}));
            assert(v.pan({50.,25.}));
            assert(v.all());
            assert(!v.zoom(ctr,0.));
        }
    }
    View bad; assert(!bad.fit({0,0,0,1},{0,0,1,1})); assert(!pin(bad,{0,0},{}));
    CloseGuard g;
    assert(!g.consume(false,false));
    assert(g.consume(true,true)); // first press closes map
    assert(g.consume(false,true)); // held at transfer gate: no transfer
    assert(g.consume(false,false)); // release: no transfer
    assert(!g.consume(false,true)); // next deliberate press may reach gate
    assert(!g.consume(false,false));
    std::cout<<samples<<" viewport points verified, 25 window dimensions; marker and release guard passed\n";
}
