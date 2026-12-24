#include "RailData.h"
#include "RailProtection.h"
#include "RailTimetable.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

namespace
{
using namespace EBMAlpine;
using namespace EBMRailTimetable;
using Monotonic=std::chrono::steady_clock;
double now()
{
    return std::chrono::duration<double>(Monotonic::now().time_since_epoch()).count();
}

void run(const Line& Track,int Hz,bool Wall)
{
    int Money=12,Calls=0;
    Service Train;
    EBMRailProtection::Signal Signal;
    EBMRailProtection::Walker Rider{{0.,0.,0.},38.,90.};
    assert(Train.start(Track));
    Audit Observer;
    Observer.enabled=true;
    const double Start=Wall?now():0.;
    double Clock=Start;
    int Total=0;
    for(int Direction:{1,-1})
    {
        const int From=Direction>0?0:5;
        assert(Train.board(From,5-From,Money,true,true)==Result::Accepted);
        assert(Observer.arm(Train,Clock));
        assert(!Observer.arm(Train,Clock));
        while(Observer.active)
        {
            if(Wall)std::this_thread::sleep_for(std::chrono::milliseconds(16));
            const double Dt=Wall?now()-Clock:(Hz?1./Hz:(1.+(Total%53))*.001);
            Clock+=Dt;
            Train.threshold(false);
            Signal.update(Train,Track,Rider,Dt);
            const Verdict Value=Observer.tick(Train,Track,Dt,Clock);
            assert(Value!=Verdict::Failure && Value!=Verdict::Waiting);
            ++Total;
            if(Value==Verdict::Arrival)
            {
                ++Calls;
                assert(Observer.legs==Calls && std::abs(Observer.expected-Observer.elapsed)<.5);
                if(Wall || Hz==60)
                {
                    std::printf("Portable stop %d, call %d, calculated %.3f s, observed %.3f s, frames %d, %.3f cm/s\n",
                        Train.station(),Calls,Observer.expected,Observer.elapsed,Observer.frames,Observer.peak);
                    std::fflush(stdout);
                }
            }
            if(Observer.frames%1200==0 && Wall)
            {
                std::printf("Measured host %.2f s leg %.2f s chainage %.2f m\n",
                    Clock-Start,Observer.elapsed,Train.distance()/100.);
                std::fflush(stdout);
            }
        }
        assert(Train.requestedExit() && Train.exit(Money,true)==Result::Accepted);
    }
    assert(Train.station()==0 && Train.arrivals()==10 && Money==8 && Calls==10);
    assert(Clock-Start>=4008.-.001 && Clock-Start<4009.);
    std::printf("%s return PASS steps %d, complete time %.6f s, fare 4\n",
                Wall?"Live portable monotonic":"Synthetic delta",Total,Clock-Start);
}

void faults(const Line& T)
{
    Audit A;
    A.enabled=true;
    int Balance=12;
    Service S;
    assert(S.start(T) && !A.arm(S,0.));
    assert(S.board(0,5,Balance,true,true)==Result::Accepted);
    assert(A.arm(S,0.));
    for(int fault:{1,2,3,4,5,6})
    {
        auto Check=A;
        auto ServiceCopy=S;
        if(fault==1)ServiceCopy.skip();
        if(fault==2)ServiceCopy.advance(100.);
        if(fault==3)ServiceCopy.exit(Balance,true);
        const double Wall=fault==4?12.:fault==5?-1.:.01;
        assert(Check.tick(ServiceCopy,T,fault==6?.9:.01,Wall)==Verdict::Failure);
    }
    auto Frozen=A;
    bool Failed=false;
    for(int i=1;i<22000 && !Failed;++i)
        Failed=Frozen.tick(S,T,.1,i*.1)==Verdict::Failure;
    assert(Failed && A.legs==0);
    assert(Audit::due(T,0)<0. && Audit::due(T,11)<0.);
}
}

int main(int argc,char** argv)
{
    const Line Track=EBMRailData::makeLine();
    assert(Track.ready);
    if(argc==2 && !std::strcmp(argv[1],"--wall-clock"))
    {
        run(Track,60,true);
        return 0;
    }
    assert(argc==1);
    faults(Track);
    for(int Hz:{0,10,15,24,30,48,60,72,90,120,165,240})run(Track,Hz,false);
}
