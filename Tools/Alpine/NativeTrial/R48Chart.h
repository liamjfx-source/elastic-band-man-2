// North-up game map. The graded operating mesh supplies heights and the
// railway supplies the curve. No web map, tile store or photographic input.
#pragma once
#include "R48SurfaceFormat.h"
#include "RailData.h"

namespace R48Chart
{
constexpr int Pixels=1024;
constexpr double Span=550000.,Left=-186000.,Top=-302000.,Scale=Span/Pixels;
struct Point {double x,y;};
inline Point pixel(double x,double y){return {(x-Left)/Scale,(y-Top)/Scale};}
inline Point pixel(EBMAlpine::Position p){return pixel(p.x,p.y);}
constexpr int index(int x,int y){return y*Pixels+x;}
constexpr int bound(int p){return std::clamp(p,0,Pixels-1);}

using Pixel=std::uint32_t; // sRGB BGRA in little endian memory
using Raster=std::vector<Pixel>;
constexpr Pixel pack(double red,double green,double blue)
{
    return 0xff000000u|(static_cast<Pixel>(std::clamp(red+.5,0.,255.))<<16)|
        (static_cast<Pixel>(std::clamp(green+.5,0.,255.))<<8)|
        static_cast<Pixel>(std::clamp(blue+.5,0.,255.));
}
inline Pixel mix(Pixel a,Pixel b,double alpha)
{
    const auto channel=[&](int n)
    {
        return (1.-alpha)*((a>>n)&255u)+alpha*((b>>n)&255u);
    };
    return pack(channel(16),channel(8),channel(0));
}

inline bool heights(const R48Surface::Data& data,std::vector<float>& z)
{
    z.assign(Pixels*Pixels,-10000.f);
    for(const auto& face:data.faces)
    {
        if(face.i>=data.vertices.size() || face.j>=data.vertices.size() ||
           face.k>=data.vertices.size())return false;
        const auto& a=data.vertices[face.i];
        const auto& b=data.vertices[face.j];
        const auto& c=data.vertices[face.k];
        const Point o=pixel(a.x,a.y),u=pixel(b.x,b.y),v=pixel(c.x,c.y);
        const double x0=std::min({o.x,u.x,v.x}),x1=std::max({o.x,u.x,v.x});
        const double y0=std::min({o.y,u.y,v.y}),y1=std::max({o.y,u.y,v.y});
        if(x1<0. || y1<0. || x0>Pixels || y0>Pixels)continue;
        const double ux=u.x-o.x,uy=u.y-o.y,vx=v.x-o.x,vy=v.y-o.y;
        const double det=ux*vy-uy*vx;
        // The surface decoder validates clockwise winding in the south-positive frame.
        if(det>=-1.e-12)return false;
        const double inv=1./det;
        for(int j=bound(static_cast<int>(y0));j<=bound(static_cast<int>(y1));++j)
        for(int i=bound(static_cast<int>(x0));i<=bound(static_cast<int>(x1));++i)
        {
            const double dx=i+.5-o.x,dy=j+.5-o.y;
            const double s=(dx*vy-dy*vx)*inv,t=(dy*ux-dx*uy)*inv;
            if(s>=-1.e-8 && t>=-1.e-8 && s+t<=1.00000001)
                z[index(i,j)]=static_cast<float>(2800.+.01*(a.z+s*(b.z-a.z)+t*(c.z-a.z)));
        }
    }
    return std::all_of(z.begin(),z.end(),[](float h){return h>400.f && h<5200.f;});
}

inline void smooth(std::vector<float>& z)
{
    // Two separable, symmetric kernels soften facets of the distant
    // triangles. This pass affects only the tint and contours of the map.
    std::vector<float> work(z.size());
    for(int reach:{1,2})
    for(int axis:{0,1})
    {
        for(int y=0;y<Pixels;++y)
        for(int x=0;x<Pixels;++x)
        {
            const auto sample=[&](int i)
            {
                return z[index(bound(x+(axis?0:i*reach)),bound(y+(axis?i*reach:0)))];
            };
            work[index(x,y)]=(sample(-2)+4.f*sample(-1)+6.f*sample(0)+4.f*sample(1)+sample(2))*.0625f;
        }
        work.swap(z);
    }
}

inline void hillshade(const std::vector<float>& z,Raster& chart)
{
    // Use two baselines. The wider stencil keeps the mountain ridges
    // legible at phone scale. The short stencil retains smaller valleys.
    chart.resize(Pixels*Pixels);
    constexpr Pixel colours[]={0x305d56u,0x548370u,0x83a481u,0xbcc292u,
        0xc5c4a8u,0xb3c1bau,0xc7d6d8u,0xe0e8e7u,0xf7faf7u};
    for(int y=0;y<Pixels;++y)
    for(int x=0;x<Pixels;++x)
    {
        const auto at=[&](int i,int j){return static_cast<double>(z[index(bound(i),bound(j))]);};
        const double h=at(x,y);
        const auto slope=[&](int i,int j)
        {
            return .5*(at(x+i,y+j)-at(x-i,y-j))/(Scale*.02)+
                   .5*(at(x+7*i,y+7*j)-at(x-7*i,y-7*j))/(Scale*.14);
        };
        const double dx=slope(1,0),dy=slope(0,1);
        const double sun=(.63+.57*dx+.52*dy)/std::sqrt(1.+dx*dx+dy*dy);
        const double tint=std::clamp((h-1400.)/249.,0.,7.9999);
        const int k=static_cast<int>(tint);
        const Pixel ink=mix(colours[k],colours[k+1],tint-k);
        const double light=std::clamp(.525+.675*sun,.27,1.18);
        const double blue=std::max(0.,1.-light);
        auto hue=pack(((ink>>16)&255u)*light+10.*blue,
                      ((ink>>8)&255u)*light+35.*blue,(ink&255u)*light+64.*blue);
        const double interval=std::abs(h-100.*std::round(h*.01));
        const double width=std::clamp(Scale*.01*std::hypot(dx,dy),.32,14.);
        const double alpha=std::clamp(1.-interval/width,0.,1.);
        hue=mix(hue,0x294a57u,alpha*(static_cast<int>(std::round(h*.01))%5==0?.49:.23));
        chart[index(x,y)]=hue;
    }
}

inline bool rail(const EBMAlpine::Line& track,Raster& chart)
{
    if(!track.ready || track.vertices.size()!=std::size(EBMRailData::Samples) ||
       chart.size()!=Pixels*Pixels)return false;
    // Find the closest centreline sample first. Adjacent short segments
    // must not repaint each other's tunnel dashes or antialiased edges.
    std::vector<float> closest(Pixels*Pixels,1000.f);
    std::vector<std::uint8_t> dash(Pixels*Pixels,0);
    for(int n=track.index.front();n<track.index.back();++n)
    {
        const auto a=pixel(track.vertices[n]),b=pixel(track.vertices[n+1]);
        if(a.x<15. || a.x>Pixels-15. || a.y<15. || a.y>Pixels-15. ||
           b.x<15. || b.x>Pixels-15. || b.y<15. || b.y>Pixels-15.)return false;
        const double dx=b.x-a.x,dy=b.y-a.y;
        const double length2=dx*dx+dy*dy;
        if(length2<1.e-6 || length2>400.)return false;
        const bool covered=EBMRailData::Samples[n].structure==2;
        const auto lowX=static_cast<int>(std::min(a.x,b.x)-9.);
        const auto lowY=static_cast<int>(std::min(a.y,b.y)-9.);
        const auto highX=static_cast<int>(std::max(a.x,b.x)+9.);
        const auto highY=static_cast<int>(std::max(a.y,b.y)+9.);
        for(int j=lowY;j<=highY;++j)
        for(int i=lowX;i<=highX;++i)
        {
            const double x=i+.5-a.x,y=j+.5-a.y;
            const double t=std::clamp((x*dx+y*dy)/length2,0.,1.);
            const double ex=x-dx*t,ey=y-dy*t;
            const double squared=ex*ex+ey*ey;
            const int id=index(i,j);
            if(squared>8.5*8.5 || squared>=closest[id])continue;
            closest[id]=static_cast<float>(squared);
            const double stage=track.arc[n]+t*(track.arc[n+1]-track.arc[n]);
            dash[id]=covered && std::fmod(stage,5400.)<2500.?1:0;
        }
    }
    for(int n=0;n<Pixels*Pixels;++n)
    {
        if(closest[n]>8.5*8.5)continue;
        const double d=std::sqrt(closest[n]);
        auto& target=chart[n];
        target=mix(target,0xf9f5dcu,std::clamp(8.5-d,0.,1.));
        target=mix(target,0x092b39u,std::clamp(6.3-d,0.,1.));
        target=mix(target,dash[n]?0x19313au:0xf85a27u,std::clamp(4.2-d,0.,1.));
    }
    return true;
}
inline bool render(const R48Surface::Data& ground,const EBMAlpine::Line& track,Raster& chart)
{
    std::vector<float> z;
    if(!heights(ground,z))return false;
    smooth(z);
    hillshade(z,chart);
    return rail(track,chart);
}
}
