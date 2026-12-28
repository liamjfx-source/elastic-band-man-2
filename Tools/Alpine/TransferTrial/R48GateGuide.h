#pragma once

#include "R48LinkState.h"
#include <algorithm>

// The village view uses the existing atlas's north-up projection.
// This overlay adds only the measured walk and the two free transfers.
// A pointer can pin a gate, never start travel or move the character.
namespace R48GateGuide
{
using Gate=R48Transfer::Gate;
using Route=R48Transfer::Route;
struct Pixel
{
    double x=0.,y=0.;
    bool finite() const {return std::isfinite(x) && std::isfinite(y);}
};
struct Frame
{
    Pixel first,last;
    bool valid() const
    {
        return first.finite() && last.finite() && last.x-first.x>30. && last.y-first.y>30.;
    }
    bool contains(Pixel p,double gap=0.) const
    {
        return valid() && p.finite() && p.x>=first.x+gap && p.x<=last.x-gap &&
               p.y>=first.y+gap && p.y<=last.y-gap;
    }

    // Clip the full walk, including a segment with both endpoints off map.
    // Trimming the line centres keeps the dark outline clear of the controls.
    bool clip(Pixel& a,Pixel& b) const
    {
        if(!valid() || !a.finite() || !b.finite())return false;
        const double dx=b.x-a.x,dy=b.y-a.y;
        if(!std::isfinite(dx) || !std::isfinite(dy) || (dx==0. && dy==0.))return false;
        double t0=0.,t1=1.;
        const auto test=[&](double delta,double distance)
        {
            if(delta==0.)return distance>=0.;
            if(delta<0.)t0=std::max(t0,distance/delta);
            else t1=std::min(t1,distance/delta);
            return t0<t1;
        };
        if(!test(-dx,a.x-first.x-4.) || !test(dx,last.x-4.-a.x) ||
           !test(-dy,a.y-first.y-4.) || !test(dy,last.y-4.-a.y))return false;
        b={a.x+t1*dx,a.y+t1*dy};
        a={a.x+t0*dx,a.y+t0*dy};
        return contains(a,3.99) && contains(b,3.99);
    }
};

// Fit the entire measured path, including intermediate turns. Use the
// world atlas scale limits and leave a label margin at both ends.
struct Fit
{
    double x=0.,y=0.,zoom=1.;
    bool ok=false;
};
inline Fit focus(const Route& route,const Frame& area,double base)
{
    if(!route.Ready || route.Count<2 || route.Count>R48Walk::Limit ||
       !area.valid() || !std::isfinite(base) || base<=0.)return {};
    auto lo=route.Path[0],hi=lo;
    for(int i=0;i<route.Count;++i)
    {
        const auto p=route.Path[i];
        if(!Route::finite(p))return {};
        lo.X=std::min(lo.X,p.X);lo.Y=std::min(lo.Y,p.Y);
        hi.X=std::max(hi.X,p.X);hi.Y=std::max(hi.Y,p.Y);
    }
    const double sx=.76*(area.last.x-area.first.x)/std::max(1.,hi.X-lo.X);
    const double sy=.76*(area.last.y-area.first.y)/std::max(1.,hi.Y-lo.Y);
    return {(lo.X+hi.X)*.5,(lo.Y+hi.Y)*.5,std::clamp(std::min(sx,sy)/base,1.,45.),true};
}

struct Markers
{
    Pixel hire,outer;
    Frame view;
    bool merged() const {return std::hypot(hire.x-outer.x,hire.y-outer.y)<30.;}
    bool visible(Gate g) const
    {
        return g==Gate::Hire ? view.contains(hire,9.) :
               g==Gate::Outside && !merged() && view.contains(outer,9.);
    }
    Gate pick(Pixel at) const
    {
        if(!view.contains(at))return Gate::Neither;
        for(Gate g:{Gate::Hire,Gate::Outside})
        {
            const auto p=g==Gate::Hire?hire:outer;
            if(visible(g) && std::hypot(at.x-p.x,at.y-p.y)<=14.)return g;
        }
        return Gate::Neither;
    }
};

template<class Plot>
Markers locate(const Route& walk,Frame area,const Plot& project)
{
    if(!walk.Ready || walk.Count<2 || walk.Count>R48Walk::Limit || !area.valid())return {};
    return {project(walk.Path[0]),project(walk.Path[walk.Count-1]),area};
}

template<class Plot,class Stroke>
int draw(const Route& walk,Frame area,const Plot& project,const Stroke& paint)
{
    if(!walk.Ready || walk.Count<2 || walk.Count>R48Walk::Limit || !area.valid())return 0;
    int count=0;
    for(int layer=0;layer<2;++layer)
    {
        auto last=project(walk.Path[0]);
        for(int i=1;i<walk.Count;++i)
        {
            auto end=project(walk.Path[i]);
            auto a=last,b=end;
            if(area.clip(a,b))
            {
                paint(a,b,layer==0);
                if(layer)++count;
            }
            last=end;
        }
    }
    return count;
}

// Mouse and touch use the same click threshold. Once a drag has occurred,
// returning to the start before releasing must never count as a new tap.
struct Gesture
{
    bool pressed=false,dragging=false;
    Pixel origin,last;
    void cancel(){*this=Gesture{};}
    void press(Pixel p)
    {
        cancel();
        if(!p.finite())return;
        pressed=true;
        origin=last=p;
    }
    Pixel move(Pixel p)
    {
        if(!p.finite()){cancel();return {};}
        if(!pressed)return {};
        if(!dragging && std::hypot(p.x-origin.x,p.y-origin.y)<6.)return {};
        const Pixel delta{p.x-last.x,p.y-last.y};
        dragging=true;
        last=p;
        return delta;
    }
    bool release(Pixel p)
    {
        const bool tap=pressed && !dragging && p.finite() &&
            std::hypot(p.x-origin.x,p.y-origin.y)<6.;
        cancel();
        return tap;
    }
};
} // namespace R48GateGuide
