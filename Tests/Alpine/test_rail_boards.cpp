#include "RailBoards.h"
#include "RailData.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace EBMRailBoards;
std::uint64_t checks=0;
void test(bool condition,const char* reason)
{
    ++checks;
    if (!condition) {std::fprintf(stderr,"Board failed: %s\n",reason);std::exit(1);}
}

void trim()
{
    for (std::size_t i=0;i<std::size(Panels);++i)
    {
        const auto& a=Panels[i];
        test(a.x+a.depth*.5<=1467.+1.e-6 && a.x-a.depth*.5>TextX &&
             a.z+a.height*.5<305. && a.z-a.height*.5>=82. &&
             std::abs(a.y)+a.width*.5<80.,"cab clearance");
        bool supported=false;
        if (!i) supported=std::abs(a.x+.5*a.depth-1467.)<1.e-6;
        for (std::size_t j=0;j<i;++j)
        {
            const auto& b=Panels[j];
            const double x=(a.depth+b.depth)*.5-std::abs(a.x-b.x);
            const double y=(a.width+b.width)*.5-std::abs(a.y-b.y);
            const double z=(a.height+b.height)*.5-std::abs(a.z-b.z);
            test(x<1.e-6 || y<1.e-6 || z<1.e-6,"intersecting trim");
            if (std::abs(x)<1.e-6 && y>0. && z>0.) supported=true;
        }
        test(supported,"floating trim");
    }
}
void allJourneys(const Line& line)
{
    for (int from=0;from<NumStations;++from)
    for (int to=0;to<NumStations;++to)
    {
        if (from==to) continue;
        Service train;
        int cash=12;
        test(read(train).station==-1 && train.start(line),"startup");
        test(train.waitFor(from,to,true)==Result::Accepted && untilDestination(train,line)<0.,"platform");
        test(train.board(from,to,cash,true,true)==Result::Accepted,"board");
        const double total=untilDestination(train,line);
        test(total>0. && total<=Schedule::Target+Schedule::Turn+.001,"time range");
        double elapsed=0.;
        const double step=.1875;
        while (!train.requestedExit() && elapsed<2040.)
        {
            const auto info=read(train);
            const auto live=untilDestination(train,line);
            test(std::abs(live+elapsed-total)<1.e-6,"ticket ETA drift");
            if (info.state==State::Next)
            {
                test(info.station==train.next() && train.phase()==Phase::Moving &&
                     info.seconds==static_cast<int>(std::ceil(train.secondsToNextOpen())),"arrival countdown");
            }
            else
            {
                test(info.station==train.station() &&
                     info.seconds==static_cast<int>(std::ceil(train.remaining())),"local countdown");
            }
            train.advance(step);
            elapsed+=step;
        }
        test(train.requestedExit() && read(train).station==to && read(train).state==State::Hold &&
             untilDestination(train,line)==0. && std::abs(elapsed-total)<=step,"held arrival");
        test(train.exit(cash,true)==Result::Accepted && read(train).state==State::AtStop &&
             untilDestination(train,line)<0.,"leave");
    }
}
}

int main()
{
    trim();
    const auto line=EBMRailData::makeLine();
    allJourneys(line);
    Service train;
    int cash=12;
    test(train.start(line) && train.board(0,5,cash,true,true)==Result::Accepted,"obstruction setup");
    train.advance(Schedule::Turn+.4);
    test(read(train).state==State::Closing,"closing");
    train.threshold(true);
    test(read(train).state==State::Opening,"reopening");
    const double open=untilDestination(train,line);
    train.advance(30.);
    test(read(train).state==State::Hold && untilDestination(train,line)<0.,"no false ETA");
    train.threshold(false);
    test(std::abs(open-.4-untilDestination(train,line))<1.e-6,"terminal dwell after reopening");
    std::printf("Onboard displays passed %llu checks, 30 ticket ETAs, holds and partition contacts\n",
                static_cast<unsigned long long>(checks));
}
