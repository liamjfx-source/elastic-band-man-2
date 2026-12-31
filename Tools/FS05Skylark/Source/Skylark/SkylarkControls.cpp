#include "SkylarkControls.h"
#include <algorithm>
#include <cmath>

namespace fs05::skylark {
namespace {
double axis(double n) {
    return std::isfinite(n) ? std::clamp(n,-1.,1.) : 0.;
}
double analog(double n) {
    n=axis(n);
    return std::abs(n)<.14 ? 0. : n;
}
double delta(double n) { return std::isfinite(n) ? std::clamp(n,-4096.,4096.) : 0.; }
double seconds(double dt) { return std::isfinite(dt) ? std::clamp(dt,0.,.125) : 0.; }
bool active(const Stick& s) {
    return analog(s.forward)!=0 || analog(s.steer)!=0 || analog(s.viewX)!=0 || analog(s.viewY)!=0 ||
           s.rise || s.lower || s.exit || s.enter || s.brake || s.reset;
}
bool changed(const Layout& l, const Layout& r) {
    return l.seated!=r.seated || l.safe.x!=r.safe.x || l.safe.y!=r.safe.y ||
           l.safe.width!=r.safe.width || l.safe.height!=r.safe.height;
}
}

bool Rect::contains(double px, double py) const {
    return px>=x && py>=y && px<x+width && py<y+height;
}
const char* Zone::label() const {
    switch(action) {
        case Button::Forward:return "Go";
        case Button::Back:return "Back";
        case Button::Left:return "Left";
        case Button::Right:return "Right";
        case Button::Rise:return "Rise";
        case Button::Lower:return "Lower";
        case Button::Brake:return "Brake";
        case Button::Exit:return "Get out";
        case Button::Board:return "Get in";
        default:return "";
    }
}
Layout Layout::make(Rect safe, bool seated) {
    Layout l;
    if (!std::isfinite(safe.x) || !std::isfinite(safe.y) || !std::isfinite(safe.width) ||
        !std::isfinite(safe.height) || safe.width<288 || safe.height<248 ||
        safe.width>32768 || safe.height>32768 || safe.x<0 || safe.y<0) return l;
    l.safe=safe;
    l.valid=true;
    l.seated=seated;
    const double unit = std::min({safe.width/6.5,safe.height/5.5,158.});
    const double gap = std::max(3.,unit*.085);
    const double bottom = safe.y+safe.height-gap-unit;
    const double left = safe.x+gap;
    const double right = safe.x+safe.width-gap-unit;
    const double pitch = unit+gap;
    if (!seated) {
        l.pads[0]={Button::Board,{right-unit,bottom-unit,unit*2,unit}};
        return l;
    }
    // Thumb cross, vertical flight pair, separate brake and deliberate exit.
    l.pads[0]={Button::Forward,{left+pitch,bottom-2*pitch,unit,unit}};
    l.pads[1]={Button::Left,{left,bottom-pitch,unit,unit}};
    l.pads[2]={Button::Right,{left+2*pitch,bottom-pitch,unit,unit}};
    l.pads[3]={Button::Back,{left+pitch,bottom,unit,unit}};
    l.pads[4]={Button::Rise,{right,bottom-2*pitch,unit,unit}};
    l.pads[5]={Button::Lower,{right,bottom-pitch,unit,unit}};
    l.pads[6]={Button::Brake,{right-pitch,bottom,2*unit+gap,unit}};
    l.pads[7]={Button::Exit,{right-.5*unit,safe.y+gap,1.5*unit,unit}};
    return l;
}
Button Layout::at(double x, double y) const {
    if (!valid || !safe.contains(x,y)) return Button::None;
    for (const auto& zone : pads)
        if (zone.box.contains(x,y)) return zone.action;
    return seated ? Button::View : Button::None;
}

void Reader::release() {
    locks = {};
    locked = oldBoard = true;
}
bool Reader::lit(Button key) const {
    if (key==Button::None || locked) return false;
    for (const auto& item : locks)
        if (item.key==key && item.finger.down) return true;
    return false;
}
const char* Reader::bindings(Device device, bool seated) {
    if (!seated) {
        if (device==Device::Xbox) return "Y   Get in";
        if (device==Device::Touch) return "Tap Get in";
        return "E or F   Get in";
    }
    if (device==Device::Xbox)
        return "Left stick   Drive     RB   Rise     LB   Lower     A   Brake     Y / B   Get out";
    if (device==Device::Touch) return "Drag to look";
    return "WASD   Drive     Space   Rise     Ctrl   Lower     Shift   Brake     E / F   Get out";
}
Commands Reader::read(const Input& in, const Layout& layout, double dt) {
    if (changed(layout,prior)) release();
    prior=layout;
    const auto& k=in.keys;
    const auto& p=in.pad;
    const bool pad=active(p);
    const bool keyboard=active(k) || delta(in.mouseX)!=0 || delta(in.mouseY)!=0 || delta(in.wheel)!=0;
    if (keyboard) last=Device::Keyboard;
    if (pad) last=Device::Xbox;
    bool viewTaken=false, touch=false;
    double orbitX=0, orbitY=0;
    for (std::size_t i=0;i<locks.size();++i) {
        const auto finger=in.touches[i];
        auto& lock=locks[i];
        if (!finger.down) { lock={}; continue; }
        touch=true;
        if (!std::isfinite(finger.x) || !std::isfinite(finger.y)) { lock={Button::None,finger}; continue; }
        if (!lock.finger.down) lock={layout.at(finger.x,finger.y),finger};
        if (lock.key==Button::View) {
            if (!viewTaken && layout.valid) {
                orbitX=180.*delta(finger.x-lock.finger.x)/layout.safe.width;
                orbitY=-115.*delta(finger.y-lock.finger.y)/layout.safe.height;
            }
            viewTaken=true;
        } else if (layout.at(finger.x,finger.y)!=lock.key) lock.key=Button::None;
        lock.finger=finger;
    }
    if (touch) last=Device::Touch;
    Commands out;
    out.device=last;
    out.held=active(k) || pad || touch;
    if (locked) {
        if (!out.held) locked=oldBoard=false;
        return out;
    }
    out.drive.throttle=axis(axis(k.forward)+analog(p.forward)+
                              double(lit(Button::Forward))-double(lit(Button::Back)));
    out.drive.steer=axis(axis(k.steer)+analog(p.steer)+
                           double(lit(Button::Right))-double(lit(Button::Left)));
    const bool rise=k.rise || p.rise || lit(Button::Rise);
    const bool lower=k.lower || p.lower || lit(Button::Lower);
    out.drive.lift=double(rise)-double(lower);
    out.drive.brake=k.brake || p.brake || lit(Button::Brake) || (rise&&lower);
    out.drive.exit=layout.seated && (k.exit || p.exit || k.enter || p.enter || lit(Button::Exit));
    const bool enter=k.enter || p.enter || lit(Button::Board);
    out.board=!layout.seated && enter && !oldBoard;
    oldBoard=enter;
    out.orbitX=delta(orbitX+delta(in.mouseX)*.25+analog(p.viewX)*seconds(dt)*122.);
    out.orbitY=delta(orbitY-delta(in.mouseY)*.2+analog(p.viewY)*seconds(dt)*72.);
    out.zoom=axis(in.wheel);
    out.reset=k.reset || p.reset;
    return out;
}

void View::update(const Commands& command, double dt, bool flying) {
    dt=seconds(dt);
    if (command.reset) { *this=View{}; return; }
    if (std::abs(command.orbitX)+std::abs(command.orbitY)>.001) {
        yaw=std::remainder(yaw+delta(command.orbitX),360.);
        pitch=std::clamp(pitch+delta(command.orbitY),-78.,16.);
    } else {
        yaw+=std::clamp(-yaw,-150.*dt,150.*dt);
        pitch+=std::clamp((flying?-23.:-14.)-pitch,-38.*dt,38.*dt);
    }
    length=std::clamp(length-axis(command.zoom)*65.,420.,1400.);
}

} // namespace fs05::skylark
