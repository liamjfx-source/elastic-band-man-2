#include "R48Deck.h"
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace R48Deck;
namespace
{
int transitions=0;
double trial(const Line& track,int hz,double maxSpeed)
{
    Service train;
    assert(train.start(track));
    EBMRailTickets::HomeTicket ticket;
    ticket.enabled=true;
    int pounds=12;
    double sum=0.;
    for(int stop=0;stop<NumStations;++stop)
    {
        const int to=target(stop);
        assert(train.station()==stop && train.doorsOpen() && pounds==cash(stop));
        assert(train.waitFor(stop,to,true)==Result::Accepted);
        const auto notice=departure(train,stop,false);
        assert(notice.end==(stop==Last?0:Last) && notice.seconds==(stop==Last || stop==0?24:15));
        Crossing trace;
        Observation now{{Door,Waiting,2.15},0.,true,stop};
        assert(trace.begin(stop,now) && !trace.begin(stop,now) && !trace.resume());
        Position velocity;
        for(int frame=0;;++frame)
        {
            const double dt=hz ? 1./hz : (10+frame%50)/1000.;
            const auto next=trace.update(stop,now,dt);
            if(next==Stage::Failed)
                std::fprintf(stderr,"Walk refusal at stop %d, Hz %d max %.1f x %.2f y %.2f v %.1f timer %.2f distance %.2f frame %d\n",
                    stop,hz,maxSpeed,now.feet.x,now.feet.y,now.speed,trace.timer,trace.distance,frame);
            assert(next!=Stage::Failed);
            if(next==Stage::AtBoard)
            {
                assert(now.active==-1 && trace.gap);
                assert(ticket.board(train,stop,to,pounds,false,true)!=Result::Accepted && pounds==cash(stop));
                assert(trace.resume() && !trace.resume());
                ++transitions;
            }
            if(next==Stage::AtDoor)
            {
                assert(now.active==stop && now.feet.x<-470.);
                assert(ticket.board(train,stop,to,pounds,true,true)==Result::Accepted);
                assert(train.skip()==Result::Accepted && train.arrivals()==static_cast<unsigned>(calls(stop+1)));
                assert(departure(train,to,false).state==State::Alighting);
                assert(ticket.leave(train,pounds,true)==Result::Accepted && pounds==cash(stop+1));
                sum+=trace.distance;
                ++transitions;
                break;
            }
            // Approximate walking inertia for portable controller testing.
            // Only the separate engine run can establish actual movement.
            // Movement consumes this input on the NEXT pre-physics tick.
            const double upcoming=hz?1./hz:(10+(frame+1)%50)/1000.;
            const auto change=trace.input*maxSpeed-velocity;
            velocity=velocity+change*std::min(1.,upcoming*1800./std::max(.0001,change.length()));
            now.feet=now.feet+velocity*upcoming;
            now.speed=velocity.length();
            now.active=eligible(now.feet.x,now.feet.y,now.feet.z)?stop:-1;
        }
    }
    assert(train.station()==0 && train.arrivals()==10 && pounds==0 && ticket.pausedAt==-1);
    return sum;
}

void refusal()
{
    const Observation initial{{Door,Waiting,2.15},0.,true,0};
    Crossing start;
    assert(!start.begin(-1,initial) && !start.begin(1,initial));
    assert(start.begin(0,initial));
    for(int i=0;i<10;++i)
    {
        auto state=start;
        auto here=initial;
        double dt=1./60.;
        if(i==0)here.walking=false;
        if(i==1)here.feet.x=-Door;
        if(i==2)here.feet.y=200.;
        if(i==3)here.speed=555.;
        if(i==4)here.speed=std::numeric_limits<double>::infinity();
        if(i==5)here.feet.z=20.;
        if(i==6)here.active=-1;
        if(i==7)dt=1.;
        if(i==8)here.feet.y=std::numeric_limits<double>::quiet_NaN();
        if(i==9)state.timer=14.;
        assert(state.update(0,here,dt)==Stage::Failed);
        assert(state.input.length()==0. && !state.resume());
    }
}
}
int main()
{
    const auto track=EBMRailData::makeLine();
    assert(track.ready);
    refusal();
    double lo=10000.,hi=0.;
    for(int hz:{0,10,15,24,30,48,60,72,90,120,165,240})
    for(double speed:{360.,420.,500.})
    {
        const auto cm=trial(track,hz,speed);
        lo=std::min(lo,cm);
        hi=std::max(hi,cm);
    }
    std::printf("PASS 36 six-ticket returns, %d transitions, 10 rejected walks, %.2f to %.2f m per test.\n",
                transitions,lo*.01,hi*.01);
}
