#pragma once
// Simulation space is metres. Unreal's conversion lives at the presentation boundary.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace bte {
constexpr double pi = 3.14159265358979323846;
constexpr double deg = pi/180.;
constexpr double tick = 1./120.;
constexpr double g = 9.81;
inline double clamp(double x,double lo=0.,double hi=1.) { return std::clamp(x,lo,hi); }
inline double ease(double x) { x=clamp(x); return x*x*(3.-2.*x); }
inline double ramp(double x,double a,double b){ return ease((x-a)/(b-a)); }
struct V {
    double x=0,y=0,z=0;
    V operator-() const {return {-x,-y,-z};}
    V operator+(V v) const {return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v) const {return {x-v.x,y-v.y,z-v.z};}
    V operator*(double k) const {return {x*k,y*k,z*k};}
    V operator/(double k) const {return *this*(1./k);}
    V& operator+=(V v){*this=*this+v;return *this;}
    V& operator-=(V v){*this=*this-v;return *this;}
    double dot(V v) const {return x*v.x+y*v.y+z*v.z;}
    V cross(V v) const {return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    double len2() const {return dot(*this);}
    double len() const {return std::sqrt(len2());}
    V unit() const {return *this/std::max(1.e-9,len());}
    V flat() const {return {x,y,0};}
    bool finite() const {return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
    V spun(double angle) const {
        double c=std::cos(angle),s=std::sin(angle);
        return {x*c-y*s,x*s+y*c,z};
    }
};
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
inline double distance(V a,V b){return (b-a).len();}
inline double horizontal(V a,V b){return (b-a).flat().len();}
inline V aim(double yaw,double pitch=0.){return V{std::cos(pitch),0,std::sin(pitch)}.spun(yaw);}
inline double bearing(V v){return std::atan2(v.y,v.x);}
inline double slope(V v){return std::atan2(v.z,v.flat().len());}
template<class T> inline T blend(T a,T b,double t){return a+(b-a)*t;}
struct Box {
    V low,high;
    bool contains(V p) const {return p.x>=low.x&&p.x<=high.x&&p.y>=low.y&&p.y<=high.y&&p.z>=low.z&&p.z<=high.z;}
    Box grow(double r) const {V v{r,r,r};return {low-v,high+v};}
    V centre() const {return (low+high)*.5;}
    V extent() const {return high-low;}
};
inline Box around(V centre,V size){return {centre-size*.5,centre+size*.5};}
struct Hit {
    double t=2.; V n{};
    explicit operator bool() const {return t<=1.;}
};
// Segment first contact, including zero-length axes, incoming normal for bounce.
inline Hit slab(V p,V q,Box box){
    V v=q-p;
    double start=0.,finish=1.;
    V n{};
    auto axis=[&](double a,double b,double mn,double mx,V dir){
        if(std::abs(b)<1.e-10)return a>=mn&&a<=mx;
        double left=(mn-a)/b,right=(mx-a)/b;
        if(left>right)std::swap(left,right);
        if(left>=start){start=left;n=b>0?-dir:dir;}
        finish=std::min(finish,right);
        return finish>=start;
    };
    if(axis(p.x,v.x,box.low.x,box.high.x,X)&&axis(p.y,v.y,box.low.y,box.high.y,Y)
       &&axis(p.z,v.z,box.low.z,box.high.z,Z))return {start,n.len2()>0?n:-v.unit()};
    return {};
}
inline Hit sphere(V p,V q,V c,double radius){
    V d=q-p,s=p-c;
    double a=d.len2(),b=s.dot(d),h=s.len2()-radius*radius;
    if(h<=0.)return {0,s.unit()};
    if(a<1.e-12||b>=0||b*b<a*h)return {};
    double t=(-b-std::sqrt(b*b-a*h))/a;
    if(t>=0&&t<=1)return {t,(s+d*t).unit()};
    return {};
}
inline V parabola(V from,V velocity,double time){return from+velocity*time-Z*(.5*g*time*time);}
inline V toPoint(V from,V to,double time){return (to-from)/time+Z*(.5*g*time);}
inline double pointLine(V a,V b,V p){
    V d=b-a;return distance(p,a+d*clamp((p-a).dot(d)/std::max(1.e-8,d.len2())));
}
// Stateless, repeatable scenery noise independent of the save and simulation.
inline double noise(uint32_t i){
    i ^= i>>16;i *= 0x7feb352du;i ^= i>>15;i *= 0x846ca68bu;i ^= i>>16;
    return double(i&0xffffffu)/16777215.;
}
}
