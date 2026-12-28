#pragma once
// Portable region-atlas viewport. No rail, fare, movement or transfer dependency.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace EBMRegionAtlas {
struct Point { double x=0., y=0.; };
struct Rect { double left=0.,top=0.,right=0.,bottom=0.;
    bool valid() const {
        return std::isfinite(left)&&std::isfinite(top)&&std::isfinite(right)&&
            std::isfinite(bottom)&&right>left&&bottom>top;
    }
    double width() const { return right-left; }
    double height() const { return bottom-top; }
    Point center() const { return {(left+right)*.5,(top+bottom)*.5}; }
    bool contains(Point p) const {
        return p.x>=left&&p.x<=right&&p.y>=top&&p.y<=bottom;
    }
};
class View {
    Rect World, Screen;
    Point Center{};
    double Scale=1.,Base=1.;
    void clamp() {
        const auto m=World.center();
        const double x=Screen.width()/(2.*Scale), y=Screen.height()/(2.*Scale);
        Center.x=x*2.>=World.width()?m.x:std::clamp(Center.x,World.left+x,World.right-x);
        Center.y=y*2.>=World.height()?m.y:std::clamp(Center.y,World.top+y,World.bottom-y);
    }
public:
    bool fit(Rect world,Rect screen) {
        if(!world.valid()||!screen.valid())return false;
        const double ratio=std::min(screen.width()/world.width(),screen.height()/world.height());
        if(!std::isfinite(ratio)||ratio<=0.)return false;
        World=world; Screen=screen; Center=world.center(); Scale=Base=ratio; return true;
    }
    bool valid() const {return World.valid()&&Screen.valid();}
    Point project(Point p) const {
        const auto m=Screen.center();
        return {m.x+(p.x-Center.x)*Scale,m.y+(p.y-Center.y)*Scale};
    }
    Point unproject(Point p) const {
        const auto m=Screen.center();
        return {Center.x+(p.x-m.x)/Scale,Center.y+(p.y-m.y)/Scale};
    }
    bool zoom(Point anchor,double factor) {
        if(!valid()||!Screen.contains(anchor)||!std::isfinite(factor)||factor<=0.) return false;
        const auto at=unproject(anchor),mid=Screen.center();
        Scale=std::clamp(Scale*factor,Base,Base*32.);
        Center={at.x-(anchor.x-mid.x)/Scale,at.y-(anchor.y-mid.y)/Scale};
        clamp(); return true;
    }
    bool pan(Point delta) {
        if(!valid()||!std::isfinite(delta.x)||!std::isfinite(delta.y))return false;
        Center.x-=delta.x/Scale; Center.y-=delta.y/Scale; clamp(); return true;
    }
    bool me(Point player) {
        if(!valid()||!std::isfinite(player.x)||!std::isfinite(player.y))return false;
        Center=player; clamp(); return true;
    }
    bool all(){return valid()&&fit(World,Screen);}
    bool visible(Point p) const {return valid()&&World.contains(p)&&Screen.contains(project(p));}
};
enum class Status { Reference, TrialRail, NativeVerified };
struct Marker{ Point location; Status status; };
inline std::optional<std::size_t> pin(const View& v,Point pixel,
                                     const std::vector<Marker>& marks,double radius=12.) {
    if(!std::isfinite(radius)||radius<0.)return std::nullopt;
    if(!v.valid()||!v.visible(v.unproject(pixel)))return std::nullopt;
    std::optional<std::size_t> found;
    double best=radius*radius;
    for(std::size_t i=0;i<marks.size();++i) {
        if(!v.visible(marks[i].location))continue;
        const auto s=v.project(marks[i].location);
        const double dx=s.x-pixel.x,dy=s.y-pixel.y,d=dx*dx+dy*dy;
        if(d<=best&&(!found||d<best)){best=d;found=i;}
    }
    return found; // Preview/geographic selection only; no gameplay dispatch.
}
// A map dismissal consumes the complete physical B press/release. The caller
// must route this before its transfer, boarding, purchase or normal input logic.
class CloseGuard{
    bool Captured=false;
public:
    bool consume(bool mapOpen,bool down) {
        if(mapOpen&&down)Captured=true;
        if(Captured){if(!down)Captured=false;return true;}
        return false;
    }
};
}
