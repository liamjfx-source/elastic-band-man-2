#include "RailMotion.h"
#include "RailData.h"
#include <cassert>
#include <iostream>
#include <limits>

int main()
{
    using namespace EBMRailMotion;
    Guide guide;
    Rig rig;
    Line blank;
    assert(!guide.fit(blank) && !rig.set(blank,guide,0.,0.));
    const auto line=EBMRailData::makeLine();
    assert(guide.fit(line));
    const double start=line.stop.front(),end=line.stop.back();
    assert(!rig.set(line,guide,start-1.,.5));
    assert(!rig.set(line,guide,end+1.,.5));
    assert(!rig.set(line,guide,start,1.01));
    assert(!rig.set(line,guide,std::numeric_limits<double>::quiet_NaN(),.5));
    double yaw=0.,wheelError=0.,stripError=0.,slide=0.,minScale=1.,maxScale=1.;
    double lower[4]={100.,100.,100.,100.};
    const double far[4]={1450.,1628.,1689.,1731.};
    int samples=0;
    for(double distance=start;distance<end+10.;distance+=10.)
    {
        const double d=(std::min)(distance,end);
        if(!rig.set(line,guide,d,0.))
        {
            std::cerr<<"Pose failed at chainage "<<d<<"\n";
            return 1;
        }
        ++samples;
        const auto& objects=rig.parts;
        for(int j=0;j<2;++j)
        {
            const auto& body=objects[j].pose;
            yaw=std::max(yaw,std::abs(std::remainder(body.yaw-objects[Trucks+j].pose.yaw,360.)));
            const Basis b(body);
            // Sample the upper rack datum in bins along the car floor and
            // equipment envelope, conservatively treating the car as solid.
            for(int u=0;u<=1750;u+=10)
            {
                const auto p=b.local(line.at(d+(j==0 ? u:-u))+Position{0.,0.,7.});
                const auto x=std::abs(p.x);
                for(int band=0;band<4;++band)
                    if(x<=far[band]+5. && (band==0 || x>=far[band-1]-5.))
                        lower[band]=std::min(lower[band],-p.z);
            }
        }
        for(int j=0;j<6;++j)
        {
            const auto& wheel=objects[Wheels+j];
            const Basis basis(wheel.pose);
            const auto base=basis.world({0.,0.,-AxleHeight});
            const double foot=d+AxleX(j);
            assert((base-line.at(foot)).length()<1.e-6);
            for(double y:{-53.,53.})
            {
                const auto p=basis.local(guide.offset(line,foot,y,0.));
                wheelError=std::max(wheelError,std::abs(p.y-y));
            }
            const auto& arm=objects[Poles+j];
            const auto strip=Basis(arm.pose).world({0.,arm.wireLateral,130.*arm.heightScale});
            const auto body=Basis(objects[j<4?0:1].pose);
            const auto live=guide.contact(line,body,d,ShoeX[j/2],j%2 ? 42.:-42.);
            stripError=std::max(stripError,(strip-body.world(live)).length());
            slide=std::max(slide,std::abs(arm.wireLateral));
            minScale=std::min(minScale,arm.heightScale);
            maxScale=std::max(maxScale,arm.heightScale);
            const double expected=-(d-start)/AxleHeight*DegPerRad;
            assert(std::abs(std::remainder(expected-wheel.pitchLocal,360.))<1.e-8);
        }
        for(int i=0;i<5;++i)
        {
            const auto& pinion=objects[Pinions+i];
            const auto& wheel=objects[Wheels+PinionAxle[i]];
            assert((pinion.pose.point-wheel.pose.point).length()<1.e-9);
            const double advance=-(d-start)/RackPitch*360./16.;
            assert(std::abs(std::remainder(advance-pinion.pitchLocal,360.))<1.e-8);
        }
    }
    std::cout<<"poses "<<samples<<", peak truck yaw "<<yaw<<" deg, wheel lateral error "
             <<wheelError<<" cm, contact error "<<stripError<<" cm, wire slide "<<slide
             <<" cm, scale "<<minScale<<".."<<maxScale<<"\n";
    std::cout<<"Peak rack height in body frame (cm)";
    for(double h:lower) std::cout<<' '<<-h;
    std::cout<<std::endl;
    assert(wheelError<.20 && stripError<.02 && yaw<7. && slide<23.);
    for (double h:lower) assert(-h<23.5);
    for (double d:line.stop)
    {
        assert(rig.set(line,guide,d,1.));
        for(int j=2;j<6;++j)
        {
            const auto& body=rig.parts[j<4?0:1].pose;
            auto p=Basis(body).local(rig.parts[j].pose.point);
            assert(std::abs((j%2?90.:-90.)-p.x)<1.e-7);
        }
        const auto nearby=teeth(line,guide,d,8000.);
        assert(nearby.size()>1850 && nearby.size()<2670);
        const auto again=teeth(line,guide,d+120.,8000.);
        std::size_t common=0;
        for(std::size_t i=0;i<nearby.size();++i)
            if((nearby[i].centre-again[0].centre).length()<1.e-4)
            {
                while(i+common<nearby.size() && common<again.size())
                {
                    assert((nearby[i+common].centre-again[common].centre).length()<1.e-4);
                    ++common;
                }
                break;
            }
        assert(common>1800);
    }
    assert(teeth(line,guide,start,-1.).empty());
    std::cout<<"PASS rigid groups, opposite doors, axle phase, collector centres and rack tile continuity\n";
}
