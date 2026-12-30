#pragma once
#include "../Core/BTEWorld.h"
#include <functional>
#include <initializer_list>
#include <map>
#include <string_view>

namespace bte::art {
// One indexed mesh description feeds both the Unreal adapter and portable inspection.
enum class Finish : uint8_t { Steel, Brass, Paint, Lacquer, Rubber, Timber, Brick, Slate,
    Tile, Cloth, Skin, Paper, Foliage, Frost, Glass, Glow, Bulb, Beam, Foam, Water, TV, Snow, Firmament, Count };
constexpr int finishes=index(Finish::Count);
struct Ink {uint32_t rgb; Finish finish=Finish::Paint;};
constexpr Ink
    iron{0x354449,Finish::Steel}, dark{0x162127,Finish::Steel}, steel{0xa9b8b9,Finish::Steel},
    zinc{0xb6c1be,Finish::Steel}, brass{0xe3a955,Finish::Brass}, bronze{0x926839,Finish::Brass},
    copper{0xb86943,Finish::Brass}, red{0xbb3029,Finish::Lacquer}, black{0x171e20,Finish::Rubber},
    petrol{0x154647},peel{0xbfa579},jade{0x1e6555},teal{0x205064},flint{0x26363a},cream{0xeee1bd},
    hazard{0xfbb329}, wet{0x42535b,Finish::Slate}, walnut{0x915232,Finish::Timber},
    oak{0xbc8757,Finish::Timber}, pine{0xddab70,Finish::Timber}, sheet{0xefdeb4,Finish::Paper},
    lemon{0xffc129,Finish::Rubber},berry{0xdd342a,Finish::Rubber},azure{0x266ad1,Finish::Rubber},
    clear{0xb4e7e1,Finish::Glass},milky{0x789da1,Finish::Frost},
    mint{0x70efc7,Finish::Glow},ember{0xff6036,Finish::Glow},warm{0xffbc66,Finish::Bulb},
    white{0xffecd1,Finish::Glow},cold{0x9cdfff,Finish::Glow},purple{0x46417d,Finish::Cloth};
constexpr std::array<Ink,3> loops{{lemon,berry,azure}};
Ink tone(Ink ink,double scale);
struct Axes {
    V x=X,y=Y,z=Z;
    V turn(V p)const{return x*p.x+y*p.y+z*p.z;}
};
Axes along(V up);
Axes spin(V axis,double angle);
struct Transform {
    V at{};Axes basis{};double scale=1.;
    V point(V p)const{return at+basis.turn(p)*scale;}
};
inline Transform about(V point,V axis,double angle){
    auto r=spin(axis,angle);return {point-r.turn(point),r,1.};
}
inline Transform operator*(Transform a,Transform b){
    return {a.point(b.at),{a.basis.turn(b.basis.x),a.basis.turn(b.basis.y),a.basis.turn(b.basis.z)},a.scale*b.scale};
}
struct Vertex {V p,n,t;double u,v;uint32_t rgb;};
struct Mesh {std::vector<Vertex> vertices;std::vector<uint32_t> indices;};
struct Light {
    V at;uint32_t tint;double lumens,range;V direction;double cone;bool shadow;
};
struct Cue {
    const Play& play; Frame film{};
    double t=0.; // local room seconds, or reporter seconds while the film is running
    bool calm=false;double vocal=0.;
    const Progress& p()const{return play.p;}
};
using Driver=std::function<Transform(const Cue&)>;
struct Group {
    std::string name;
    Driver animate;
    std::map<Finish,Mesh> sections;
    std::vector<Light> lights;
    bool casts=true;
};
using SetPieces=std::vector<Group>;
struct Profile {double z,r;};
struct Mill {
    SetPieces& parts;
    size_t group=0;
    Transform local{};
    int detail=2;
    explicit Mill(SetPieces& all,const char* title="Hardware",int quality=2);
    Mill newPart(const char* name,Driver driver={},bool shadow=true)const;
    Mill offset(V p,Axes basis={},double scale=1.)const;
    Mill moved(Transform t)const{return offset(t.at,t.basis,t.scale);}
    Group& batch(){return parts[group];}
    void light(V at,uint32_t tint,double lumens,double range,V direction={},double cone=60.,bool shadow=false);
    // All solid surfaces use outward normals. UV units are metres unless explicitly decal space.
    // Parametric UV patch. U cross V is the outside. Periodic seams share a normal.
    void cloth(int across,int up,double width,double height,Ink ink,
               const std::function<V(double,double)>& surface,bool periodic=false);
    void quad(V a,V b,V c,V d,Ink ink,bool tile=true);
    void tri(V a,V b,V c,Ink ink);
    void plate(V centre,V dimensions,Ink ink,double round=.0);
    void bar(V a,V b,double width,double depth,Ink ink,double bevel=.0);
    void lathe(V a,V b,std::initializer_list<Profile> profile,Ink ink,int count=18);
    void tube(V a,V b,double r,Ink ink,int n=12);
    void cone(V a,V b,double r1,double r2,Ink ink,int n=12);
    void egg(V p,V radii,Ink ink,int n=16,int m=10);
    void orb(V p,double r,Ink ink,int n=12);
    void line(const std::vector<V>& path,double radius,Ink ink,int n=8,bool loop=false);
    void bend(V start,V ctrl,V end,double r,Ink ink,int samples=12);
    void ring(V centre,V axis,double radius,double width,Ink ink,int n=22,double start=0.,double stop=2*pi);
    void bolt(V p,V normal,double r=.012,Ink ink=brass);
    void stripe(V p,V across,V up,double w,double h,Ink color=hazard,double pitch=.21);
    void type(std::string_view text,V centre,V right,V up,double height,Ink ink,double squeeze=1.);
    void text(std::string_view text,V centre,double height,Ink ink,double squeeze=1.){type(text,centre,Y,Z,height,ink,squeeze);}
private:
    uint32_t vert(Mesh& mesh,V p,V n,V tangent,double u,double v,Ink ink)const;
    static void face(Mesh& mesh,uint32_t a,uint32_t b,uint32_t c,uint32_t d);
};
struct Budget {size_t vertices=0,triangles=0,batches=0,lights=0,dynamic=0;};
Budget budget(const SetPieces& scene);
// Count authored source geometry only. RAM, overdraw, and actual frame and
// upload costs must be measured separately in each native build.
inline bool withinLimits(const Budget& b,int tier,bool moving=false){
    if(moving)return b.vertices<=25000&&b.triangles<=28000&&b.batches<=64;
    bool compact=tier==1;
    return b.vertices!=0&&b.triangles!=0&&b.batches!=0&&
        b.vertices<=(compact?740000u:1180000u)&&b.triangles<=(compact?750000u:1260000u)&&
        b.batches<=560&&b.dynamic<=240;
}
inline Transform hide(bool hidden){return {{},{},hidden?0.:1.};}
inline V lerpPoint(V a,V m,V b,double t){return blend(blend(a,m,t),blend(m,b,t),t);}
}
