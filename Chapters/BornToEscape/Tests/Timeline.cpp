#include "Core/BTELayout.h"
#include "Core/BTEStretch.h"
#include <iostream>
#include <iomanip>
#include <cassert>
using namespace bte;
int main(){
    std::cout<<std::fixed<<std::setprecision(5);
    std::cout<<"{\"fps\":100,\"end\":4500,\"camera\":[\n";
    int sweeps=0,prev=0;
    double last=0;
    int previous=-1;
    Lens anchor{};
    double maxError=0.,minDot=1.,maxFov=0.;int evaluations=0;
    for(const auto& shot:shots){assert(shot.start==last&&shot.end>shot.start);last=shot.end;}
    assert(last==45.);
    for(int k=0;k<=4500;k++){
        double t=k/100.;
        auto f=frame(t);auto lens=worldLens(f);
        if(t>=30.15&&t<35.){
            if(f.lights.pulse!=0&&f.lights.pulse!=prev)sweeps++;
            prev=f.lights.pulse;
        }
        assert(lens.eye.finite()&&lens.look.finite()&&distance(lens.eye,lens.look)>.15);
        if(k>=1400&&k<2075)assert(f.cut==Cut::Hands);
        if(k>=4190&&k<=4500)assert(horizontal(lens.eye,chamberSpawn)>.55);
        // Explicit last key before every hard cut prevents interpolation through scenery.
        if(k%10&&f.cut==frame(t+.01000001).cut&&f.cut==frame(t-.00999999).cut)continue;
        // Rehearse the actual linear transforms, Euler rotation channels and
        // focal-length keys used by the UE sequencer. Check the in-between
        // frames as well as every authored cut against the runtime tolerances.
        if(previous>=0){
            auto a=anchor.look-anchor.eye,b=lens.look-lens.eye;
            for(int i=previous;i<k;++i){
                auto exact=worldLens(frame(i*.01));
                double r=double(i-previous)/(k-previous);
                V loc=anchor.eye*(1.-r)+lens.eye*r;
                V direction=aim((1.-r)*bearing(a)+r*bearing(b),(1.-r)*slope(a)+r*slope(b));
                double focal=(1.-r)/std::tan(anchor.fov*deg*.5)+r/std::tan(lens.fov*deg*.5);
                double fov=2.*std::atan(1./focal)/deg;
                maxError=std::max(maxError,distance(loc,exact.eye));
                minDot=std::min(minDot,direction.dot((exact.look-exact.eye).unit()));
                maxFov=std::max(maxFov,std::abs(fov-exact.fov));++evaluations;
            }
        }
        previous=k;anchor=lens;
        V p=lens.eye*100.,d=lens.look-lens.eye;
        if(k)std::cout<<",\n";
        std::cout<<"["<<k<<","<<p.x<<","<<p.y<<","<<p.z<<",0,"<<slope(d)/deg<<","<<bearing(d)/deg<<","<<lens.fov<<"]";
    }
    std::cerr<<"Sequencer source: "<<evaluations<<" playback ticks, max distance "<<maxError
             <<" m, max heading "<<std::acos(clamp(minDot,-1.,1.))/deg<<" deg, max FOV "<<maxFov<<" deg\n";
    assert(evaluations==4500&&maxError<lensToleranceMetres&&minDot>headingToleranceDot&&maxFov<fovToleranceDeg);
    assert(sweeps==3&&frame(16.9).tech>.97&&frame(16.9).coil==0&&frame(19.7).coil>.99);
    assert(frame(24.5).lock==1&&frame(45.).coil==0&&frame(45.).cut==Cut::Free);
    assert(torches(1.32,true).intensity==torches(1.49,true).intensity);
    std::cout<<"\n]}\n";
}
