// Compare a single-stop skip with the ordinary clock on every directed
// journey, including frames within both door motions at each station.
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
using namespace EBMAlpine;
namespace
{
unsigned samples=0;

void compare(const Service& train,const Line& route,double offset,int here,int next)
{
    auto one=train;
    one.advance(offset);
    assert(one.riding() && one.arrivals()==train.arrivals());
    auto clock=one;
    const double seconds=clock.secondsToNextOpen();
    clock.advance(seconds+1.e-6);
    assert(clock.doorsOpen() && clock.station()==next && clock.velocity()==0.);
    assert(one.nextCall()==Result::Accepted);
    assert(one.arrivals()==train.arrivals()+1 && one.arrivals()==clock.arrivals());
    assert(one.station()==next && one.station()==clock.station() && one.way()==clock.way());
    assert(one.target()==train.target() && one.boardedAt()==here);
    assert(one.distance()==route.stop[next] && one.distance()==clock.distance());
    assert(one.velocity()==0. && one.door()==1. && one.phase()==clock.phase());
    assert(one.remaining()==(next==0 || next==5?Schedule::Turn:Schedule::Dwell));
    assert(std::abs(one.remaining()-clock.remaining())<.0001);
    assert(one.requestedExit()==(next==one.target()));
    if(one.requestedExit())
    {
        const auto held=one.arrivals();
        assert(one.nextCall()==Result::WrongStop && one.arrivals()==held);
        int balance=6;
        assert(one.exit(balance,false)==Result::Unsafe && one.held());
        assert(one.nextCall()==Result::WrongStop && one.held() && balance==6);
    }
    ++samples;
}

void paid(const Line& line,int from,int to)
{
    Service train;
    int cash=12;
    assert(train.nextCall()==Result::Unavailable);
    assert(train.start(line) && train.nextCall()==Result::OffTrain);
    assert(train.waitFor(from,to,true)==Result::Accepted);
    assert(train.board(from,to,cash,true,true)==Result::Accepted && cash==10);
    const auto start=train.arrivals();
    while(!train.requestedExit())
    {
        const int next=train.next();
        const auto length=train.secondsToNextOpen(),open=train.remaining();
        for(double offset:{0.,.5,open/2.,open-.001,open,open+.8,open+1.6,open+2.,open+13.,
                           length*.5,length-15.,length-3.,length-1.59,length-.8,length-.0001})
            compare(train,line,offset,from,next);
        // Dense samples through the running and braking portions too.
        for(double offset=0.;offset<length-1.e-5;offset+=.25)compare(train,line,offset,from,next);
        assert(train.nextCall()==Result::Accepted && train.station()==next);
        assert(train.boardedAt()==from && train.target()==to && train.riding() && cash==10);
        if(next!=to)
        {
            auto interrupted=train;
            int left=cash;
            assert(interrupted.exit(left,true)==Result::Accepted && left==cash);
            assert(interrupted.nextCall()==Result::OffTrain);
            auto rest=train;
            assert(rest.skip()==Result::Accepted && rest.station()==to);
        }
    }
    assert(train.arrivals()==start+static_cast<unsigned>(std::abs(from-to)));
    assert(train.exit(cash,true)==Result::Accepted && cash==10 && !train.riding());
}

void protection(const Line& line)
{
    Service train;
    int coins=4;
    assert(train.start(line) && train.board(0,5,coins,true,true)==Result::Accepted);
    for(double offset:{0.,1.,24.12,26.,132.})
    {
        auto stopped=train;
        stopped.advance(offset);
        stopped.threshold(true);
        const auto previous=stopped.distance();
        assert(stopped.nextCall()==Result::Unsafe && stopped.distance()==previous);
        assert(stopped.arrivals()==0 && stopped.target()==5);
        stopped.threshold(false);
        if(stopped.phase()==Phase::Opening)
        {
            assert(stopped.nextCall()==Result::Unsafe);
            stopped.advance(stopped.remaining());
            assert(stopped.doorsOpen() && !stopped.arrivals());
        }
        assert(stopped.nextCall()==Result::Accepted && stopped.station()==1 && stopped.arrivals()==1);
    }
    assert(train.skip()==Result::Accepted && train.exit(coins,true)==Result::Accepted && coins==2);
    EBMRailTickets::HomeTicket home{true,-1};
    for(int k=5;k>0;--k)
    {
        assert(home.board(train,k,0,coins,true,true)==Result::Accepted && coins==0);
        assert(train.nextCall()==Result::Accepted && train.station()==k-1);
        assert(home.leave(train,coins,true)==Result::Accepted && coins==0);
        assert(home.pausedAt==(k==1?-1:k-1));
    }
    assert(train.station()==0 && !train.riding() && train.arrivals()==10);
}
}
int main()
{
    const auto line=EBMRailData::makeLine();
    assert(line.ready);
    for(int from=0;from<6;++from)for(int to=0;to<6;++to)if(from!=to)paid(line,from,to);
    protection(line);
    std::printf("PASS %u next-call comparisons, all 30 station pairs, occupied thresholds, 4 paid return breaks.\n",
                samples);
}
