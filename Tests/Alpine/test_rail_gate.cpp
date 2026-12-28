#include "R48GateGuide.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace R48GateGuide;
int main()
{
    const double invalid=std::numeric_limits<double>::quiet_NaN();
    const auto frame=Frame{{100.,200.},{600.,450.}};
    for(double offset:{-75.,0.,75.})
    {
        Pixel l{-50.,325.+offset},r{800.,325.+offset};
        assert(frame.clip(l,r) && l.x==104. && r.x==596.);
        Pixel t{350.+offset,100.},b{350.+offset,700.};
        assert(frame.clip(b,t) && std::abs(b.y-446.)<1.e-6 && std::abs(t.y-204.)<1.e-6);
        Pixel outside{100.+offset,130.},other{400.,132.};
        assert(!frame.clip(outside,other));
        other={invalid,3.};
        assert(!frame.clip(outside,other));
    }
    Gesture input;
    const Pixel at{300.,251.};
    input.press(at);
    assert(input.release({302.,250.}) && !input.release(at));
    input.press(at);
    assert(input.move({302.,251.}).x==0.);
    assert(input.move({307.,251.}).x==7.);
    assert(input.move(at).x==-7. && !input.release(at));
    input.press(at);
    input.cancel();
    assert(!input.release(at));
    input.press(at);
    assert(!input.release({306.,251.}));
    input.press(at);
    input.move({invalid,3.});
    assert(!input.pressed && !input.release(at));

    // A mock measured file with a right-angle turn. Neither these values
    // nor a fabricated village are included in the actual atlas adapter.
    Route path;
    assert(path.add({4838.,59047.,2096.59}));
    for(int i=1;i<=90;++i)assert(path.add({4838.,59047.-i*25.,2096.59-3.*i}));
    for(int i=1;i<=19;++i)assert(path.add({4838.+i*100.,56797.,1826.59+2.*i}));
    assert(path.begin() && path.Count==110);
    int views=0,strokes=0,visits=0,merged=0;
    for(double width:{320.,390.,640.,1024.,1440.,1920.,3840.})
    for(double height:{360.,480.,720.,900.,1440.,2160.})
    for(double scale:{.001,.005,.01,.012,.025,.05,.125,.25})
    for(double x:{-.5,.01,.05,.3,.5,.87,1.25})
    for(double y:{-.3,.035,.45,.6,.9,1.3})
    {
        const Frame area{{20.,100.},{width-20.,height-86.}};
        const auto plot=[=](R48Walk::Point p)
        {
            return Pixel{width*x+(p.X-4838.)*scale,height*y-(p.Y-59047.)*scale};
        };
        const auto fit=focus(path,area,scale*.02);
        assert(fit.ok && fit.zoom>=1. && fit.zoom<=45.);
        assert(!focus(path,area,invalid).ok && !focus(path,area,0.).ok);
        if(fit.zoom>1.)
        {
            for(int i=0;i<path.Count;++i)
            {
                const auto q=path.Path[i];
                const Pixel point{(area.first.x+area.last.x)*.5+(q.X-fit.x)*scale*.02*fit.zoom,
                                  (area.first.y+area.last.y)*.5-(q.Y-fit.y)*scale*.02*fit.zoom};
                assert(area.contains(point,10.));
            }
        }
        const auto pins=locate(path,area,plot);
        int under=0,over=0;
        const auto line=[&](Pixel a,Pixel b,bool shadow)
        {
            assert(area.contains(a,3.99) && area.contains(b,3.99));
            if(shadow){assert(!over);++under;}else ++over;
        };
        const int n=draw(path,area,plot,line);
        assert(n==under && over==under && n<path.Count);
        strokes+=n;
        for(auto gate:{Gate::Hire,Gate::Outside})
        {
            const auto p=gate==Gate::Hire?pins.hire:pins.outer;
            if(!pins.visible(gate))continue;
            assert(pins.pick(p)==gate);
            assert(pins.pick({p.x+5.,p.y-5.})==gate);
            ++visits;
        }
        assert(pins.pick({invalid,0.})==Gate::Neither);
        assert(pins.pick({0.,10.})==Gate::Neither);
        if(pins.merged()){++merged;assert(!pins.visible(Gate::Outside));}
        ++views;
    }
    assert(visits>2000 && strokes>100000 && merged>0);
    std::printf("PASS %d atlas views, %d clipped segments, %d visible entrance taps, %d grouped views.\n",
                views,strokes,visits,merged);
}
