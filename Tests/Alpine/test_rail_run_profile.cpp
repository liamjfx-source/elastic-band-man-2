#include "R48RunProfile.h"
#include "RailData.h"
#include "R48Lighting.h"
#include "R48ForestFormat.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <iterator>
#include <string>

namespace
{
using namespace EBMAlpine;
using namespace R48RunProfile;
int measured=0;

Service paid(const Line& line)
{
    Service v;
    int cash=12;
    assert(v.start(line) && v.waitFor(0,5,true)==Result::Accepted);
    assert(v.board(0,5,cash,true,true)==Result::Accepted && cash==10);
    return v;
}

void verify(const Line& line,const R48Forest::Stand& trees,int hz)
{
    EBMRailLamps::Lighting lights;
    assert(lights.fit(line));
    auto train=paid(line);
    Run report;
    double now=120.;
    assert(!report.start(now) && !report.summit(train) && !report.prepare(train,1));
    for (int i=0;i<Count;++i)
    {
        assert(report.prepare(train,i) && !report.prepare(train,i+1));
        const auto& item=Cases[i];
        assert(report.start(now) && !report.start(now));
        assert(item.view>=0 && item.view<=3 && train.station()==item.stop);
        const auto distance=train.distance();
        while (report.recording)
        {
            ++measured;
            const double dt=1./hz;
            now+=dt;
            // Simulate one wall-clock hitch without artificially moving the
            // game. It must survive in the raw sequence.
            if (report.microseconds.size()==4) now+=.135;
            report.tick(train,dt,now);
            assert(!report.failed && report.inSection(train));
            assert(train.distance()>distance);
            assert(lights.cover(train.distance())==(i==1?1.:0.));
        }
        assert(report.complete && !report.start(now));
        assert(std::abs(report.position-item.begin-Duration)<1.e-7);
        assert(report.microseconds.size()==static_cast<std::size_t>(hz*8));
        assert(report.microseconds[4]>=135000);
        const auto where=line.at(train.distance());
        int nearby=0;
        for (const auto& p:trees.rows)
            if (std::hypot(p.east-where.x,p.south-where.y)<5500.) ++nearby;
        if(i==3)assert(nearby==126);
        if(i==2)assert(nearby>60);
        if(i>=4)assert(nearby==0);
        if(hz==60)std::printf("%s t=%.1f s=%.2f m step=%.3f m trees=%d\n",
            item.stem,report.position,train.distance()*.01,(train.distance()-distance)*.01,nearby);
        now+=3.;
    }
    assert(report.summit(train) && !report.summit(train));
}

void rejected(const Line& line)
{
    for (const double invalid:{0.,-1.,31.,std::numeric_limits<double>::infinity(),
                               std::numeric_limits<double>::quiet_NaN()})
    {
        auto train=paid(line);
        Run r;
        assert(r.prepare(train,0));
        assert(!r.start(std::numeric_limits<double>::quiet_NaN()) && r.start(0.));
        r.tick(train,.1,invalid);
        assert(r.failed && !r.recording && !r.start(0.) && !r.summit(train));
    }
    auto train=paid(line);
    Run r;
    assert(r.prepare(train,0) && r.start(0.));
    r.tick(train,8.,8.);
    assert(r.failed && !r.complete && !r.prepare(train,1));
}
}

int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<char> data((std::istreambuf_iterator<char>(input)),{});
    R48Forest::Stand trees;
    assert(trees.decode(data.data(),data.size()));
    const auto line=EBMRailData::makeLine();
    assert(line.ready);
    for(int hz:{20,24,30,60,90,120,144,240})verify(line,trees,hz);
    rejected(line);
    std::printf("R48 moving profile passed %d synthetic frame intervals\n",measured);
}
