#pragma once
// Six authored silhouettes, shared by the native trial and Blender preview.
// Geometry is local centimetres, 1 m nominal radius and 10 m above grade.
// Faces wind clockwise from outside, like the rail trial landscape.
#include <cmath>
#include <cstdint>
#include <vector>

namespace R48Canopy
{
inline constexpr int Variants=6;
inline constexpr int Tones=4;
inline constexpr std::uint32_t Palette[Variants][Tones]={
    {0x654536,0x1a332f,0x2b5041,0x4b7255},
    {0x634d3e,0x1b3736,0x285047,0x416557},
    {0x755439,0x34492f,0x627a42,0x879354},
    {0x705242,0x30482f,0x4d7040,0x768950},
    {0x675149,0x243d39,0x33564b,0x5b8072},
    {0x604536,0x223938,0x365750,0x547866}
};

struct Point {double x,y,z;};
struct Face {Point a,b,c; int tone;};
struct Shape
{
    std::vector<Face> faces;
    std::uint32_t seed=0;
    bool fine=false;
    double noise()
    {
        seed=seed*1664525u+1013904223u;
        return (seed>>8)/16777216.;
    }

    static Point polar(double angle,double radius,double z)
    {
        return {std::cos(angle)*radius,std::sin(angle)*radius,z};
    }

    void add(Point a,Point b,Point c,int colour)
    {
        faces.push_back({a,b,c,colour});
    }

    // Tapered bark with a shallow root flare. Embed the bottom into the
    // landscape to cover cross-slope and centimetre rounding at the root.
    void bole(double top,double scale)
    {
        constexpr int sides=8;
        for(int i=0;i<sides;++i)
        {
            const double a=i*6.283185307179586/sides,b=((i+1)%sides)*6.283185307179586/sides;
            const double heights[]={-115.,12.,top*.43,top};
            const double radii[]={11.5,8.1,5.2,1.45};
            for(int j=0;j<3;++j)
            {
                const auto p=polar(a,radii[j]*scale,heights[j]);
                const auto q=polar(b,radii[j]*scale,heights[j]);
                const auto r=polar(b,radii[j+1]*scale,heights[j+1]);
                const auto s=polar(a,radii[j+1]*scale,heights[j+1]);
                add(p,r,q,0);add(p,s,r,0);
                if(!j)add({0.,0.,heights[j]},p,q,0);
                if(j==2)add({0.,0.,top},r,s,0);
            }
        }
    }

    // Small, tapered branchlets break up the skyline close to a window.
    // Keep the random stream independent of the six base silhouettes.
    void shoots(double a,double radius,double opening,double base,double drop,double depth,int tone)
    {
        const std::uint32_t saved=seed;
        seed^=0x39bc041fu;
        const auto triangle=[&](Point p,Point q,Point r,Point opposite,int colour)
        {
            const Point u={q.x-p.x,q.y-p.y,q.z-p.z},v={r.x-p.x,r.y-p.y,r.z-p.z};
            const double inward=(u.y*v.z-u.z*v.y)*(opposite.x-p.x)+
                (u.z*v.x-u.x*v.z)*(opposite.y-p.y)+(u.x*v.y-u.y*v.x)*(opposite.z-p.z);
            if(inward<0.)add(p,r,q,colour);else add(p,q,r,colour);
        };
        for(int strand=0;strand<7;++strand)
        {
            const double t=(strand+.19+.55*noise())/7.;
            const double s=(.19+.66*t)*radius;
            const double d=base+depth*(.26-.25*t)-drop*t;
            for(double side:{-1.,1.})
            {
                const auto p=polar(a,s,d);
                const auto q=polar(a+opening*.14*side,s+radius*.115,d+.08*depth);
                const auto r=polar(a+opening*(.35+.20*noise())*side,s+.082*radius,d-depth*(.29+.22*noise()));
                const auto end=polar(a+side*opening*(.99+.80*noise())*(1.21-.65*t),
                                     std::fmin(99.8,s+(.20+.21*noise())*radius),
                                     d+depth*(.34-.99*noise()));
                const int tint=noise()<.32?3:tone;
                triangle(p,q,r,end,1);
                triangle(p,end,q,r,tint);
                triangle(q,end,r,p,tint);
                triangle(r,end,p,q,noise()<.44?1:2);
            }
        }
        seed=saved;
    }

    // Each bough has an elevated ridge, an asymmetric fan of tuft tips,
    // a drooping skirt, a shaded underside and a short upswept leader.
    void bough(double a,double radius,double opening,double base,double drop,double depth,int tone)
    {
        const auto tip=polar(a,radius,base-drop+.18*depth);
        const auto stem=polar(a,2.,base+.27*depth);
        const auto ridge=polar(a,radius*.50,base+.33*depth-.24*drop);
        const auto low=polar(a,radius*.38,base-.74*drop-.36*depth);
        const auto left=polar(a-opening,radius*(.48+.27*noise()),base-.85*drop-.27*depth);
        const auto right=polar(a+opening,radius*(.48+.27*noise()),base-.90*drop-.18*depth);
        const auto lobeL=polar(a-opening*.38,radius*(.74+.20*noise()),base-drop-.40*depth);
        const auto lobeR=polar(a+opening*.44,radius*(.71+.19*noise()),base-drop-.31*depth);
        if(fine)
        {
            shoots(a,radius,opening,base,drop,depth,tone);
            return;
        }
        const Point edge[]={stem,left,lobeL,tip,lobeR,right,stem};
        for(int j=0;j<6;++j)
        {
            add(ridge,edge[j+1],edge[j],j==0||j==5?2:tone);
            add(low,edge[j],edge[j+1],1);
        }
    }

    void create(int variant,bool details=false)
    {
        faces.clear();
        fine=details;
        if(variant<0 || variant>=Variants)return;
        seed=486511u+static_cast<std::uint32_t>(variant)*2017u;
        const bool pine=variant>=4,larch=variant==2||variant==3;
        const int rows=(pine?8:(larch?10:11))+(variant%2);
        const double fraction=pine?.35:(larch?.37:.39);
        const double skew=noise()*6.;
        if(!fine)bole(961.,pine?1.16:(larch?.81:.96));
        for(int i=0;i<rows;++i)
        {
            const double t=static_cast<double>(i)/rows;
            const double bulb=pine?(1.-std::pow(t,2.25))*(.69+.38*std::sin(3.05*t)):
                (larch?1.-.78*t:.995-.82*t);
            const double z=1000.*(fraction+t*(.947-fraction));
            const int count=(larch?7:9)-static_cast<int>(t*3.);
            const double phase=skew+i*2.399963+noise()*.32;
            for(int j=0;j<count;++j)
            {
                const double a=phase+6.283185307179586*(j+.20*noise())/count;
                if(noise()<(larch?.145:.044) && j>1)continue;
                const double span=99.*std::fmin(1.,bulb)*(.79+.21*noise());
                const double drape=(pine?21.:(larch?44.:63.))*(1.-.67*t)*(.80+.33*noise());
                const double width=(pine?4.7:(larch?3.3:4.1))/count*(.92+.16*noise());
                const double depth=(pine?99.:(larch?68.:88.))*(1.-.58*t);
                bough(a,span,width,z+noise()*21.,drape,depth,noise()<.32+.30*t?3:2);
            }
        }
        if(fine)return;
        // A closed crown connects the leader with the last whorl.
        for(int i=0;i<7;++i)
        {
            const double a=i*6.283185307179586/7.,b=((i+1)%7)*6.283185307179586/7.;
            const double radius=pine?23.:14.;
            const auto u=polar(a,radius,901.+11.*std::sin(a*3.));
            const auto v=polar(b,radius,901.+11.*std::sin(b*3.));
            add({0.,0.,1000.},v,u,i%3?2:3);
            add({0.,0.,866.},u,v,1);
        }
    }
};
} // namespace R48Canopy
