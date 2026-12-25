#include "R48Deck.h"
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace R48Deck;
namespace
{
int transitions=0,repositions=0;
double shortestBack=1.e6,longestBack=0.;

Observation crossBack(int stop,int hz,double maxSpeed)
{
    Crossing cross;
    Observation now{{-Door,Waiting,2.15},0.,true,stop};
    assert(!cross.begin(stop,now));
    assert(cross.begin(stop,now,true));
    Position speed;
    for(int frame=0;;++frame)
    {
        const double dt=hz ? 1./hz:(10+frame%50)/1000.;
        const auto phase=cross.update(stop,now,dt);
        assert(phase!=Stage::Failed);
        if(phase==Stage::AtBoard)
        {
            assert(now.active==-1 && cross.gap && cross.fromB);
            assert(cross.resume());
        }
        if(phase==Stage::AtDoor)
        {
            assert(now.active==stop && now.feet.x>470. && now.speed<=5.);
            shortestBack=std::min(shortestBack,cross.distance);
            longestBack=std::max(longestBack,cross.distance);
            ++repositions;
            return now;
        }
        const double upcoming=hz?1./hz:(10+(frame+1)%50)/1000.;
        const auto change=cross.input*maxSpeed-speed;
        speed=speed+change*std::min(1.,upcoming*1800./std::max(.0001,change.length()));
        now.feet=now.feet+speed*upcoming;
        now.speed=speed.length();
        now.active=eligible(now.feet.x,now.feet.y,now.feet.z)?stop:-1;
    }
}
double trial(const Line& track,int hz,double maxSpeed)
{
    Service train;
    assert(train.start(track));
    EBMRailTickets::HomeTicket ticket;
    ticket.enabled=true;
    int pounds=12;
    double sum=0.;
    Observation now{{Door,Waiting,2.15},0.,true,0};
    for(int stop=0;stop<NumStations;++stop)
    {
        const int to=target(stop);
        assert(train.station()==stop && train.doorsOpen() && pounds==cash(stop));
        assert(train.waitFor(stop,to,true)==Result::Accepted);
        const auto notice=departure(train,stop,false);
        assert(notice.end==(stop==Last?0:Last) && notice.seconds==(stop==Last || stop==0?24:15));
        Crossing trace;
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
                now=crossBack(to,hz,maxSpeed);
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

// Vary player acceleration and frame time. Only the optional native
// check can prove the UE floor sweeps on the installed terrain.
double access(int stop,int hz,double maxSpeed,int disruption)
{
    using Ramp=EBMInfra::Ramp;
    Excursion route;
    Observation now{{Door,Waiting,2.15},0.,true,stop};
    Position velocity;
    int pauses=0;
    for(int frame=0;frame<100000;++frame)
    {
        const double dt=hz ? 1./hz : (10+frame%50)/1000.;
        const bool lower=route.leg==Leg::Descend && now.feet.y>1010.;
        if(disruption && lower)
        {
            if(disruption==1)now.feet.y+=400.;
            if(disruption==2)now.feet.x+=125.;
            if(disruption==3)now.feet.z-=25.;
            if(disruption==4)now.walking=false;
            if(disruption==5)now.speed=1000.;
            if(disruption==6)now.active=stop;
            if(disruption==7)route.active=78.;
            if(disruption==8)now.feet.x=std::numeric_limits<double>::quiet_NaN();
            if(disruption==9)now.speed=std::numeric_limits<double>::quiet_NaN();
            assert(route.update(stop,now,dt)==Leg::Failed);
            assert(!route.resume() && route.input.length()==0.);
            return 0.;
        }
        const auto next=route.update(stop,now,dt);
        if(next==Leg::Failed)
            std::fprintf(stderr,"Ramp walk refusal at stop %d, Hz %d max %.1f x %.2f y %.2f z %.2f v %.1f timer %.2f distance %.2f frame %d\n",
                stop,hz,maxSpeed,now.feet.x,now.feet.y,now.feet.z,now.speed,route.active,route.distance,frame);
        assert(next!=Leg::Failed);
        if(next==Leg::Outside)
        {
            assert(!disruption && now.active==-1 && route.down && !route.up && now.feet.z< -110.);
            if(++pauses>50)assert(route.resume() && !route.resume());
        }
        if(next==Leg::Complete)
        {
            assert(now.active==stop && route.down && route.up && route.peak<9. && pauses==51);
            assert(!route.resume() && route.input.length()==0.);
            return route.distance;
        }
        const double upcoming=hz?1./hz:(10+(frame+1)%50)/1000.;
        const auto change=route.input*maxSpeed-velocity;
        velocity=velocity+change*std::min(1.,upcoming*1800./std::max(.0001,change.length()));
        now.feet=now.feet+velocity*upcoming;
        const double bias=now.feet.y>=Ramp::Bottom ? (stop-2.5)*1.4 : 0.;
        now.feet.z=Ramp::surface(now.feet.y)-58.+2.15+bias;
        now.speed=velocity.length();
        now.active=eligible(now.feet.x,now.feet.y,now.feet.z)?stop:-1;
    }
    assert(false);
    return -1.;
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
    double lo=10000.,hi=0.,minAccess=10000.,maxAccess=0.;
    for(int fail=1;fail<=9;++fail)assert(access(2,60,360.,fail)==0.);
    for(int hz:{0,10,15,24,30,48,60,72,90,120,165,240})
    for(double speed:{360.,420.,500.})
    {
        for(int stop=0;stop<NumStations;++stop)
        {
            const double ramp=access(stop,hz,speed,0);
            minAccess=std::min(minAccess,ramp);
            maxAccess=std::max(maxAccess,ramp);
        }
        const auto cm=trial(track,hz,speed);
        lo=std::min(lo,cm);
        hi=std::max(hi,cm);
    }
    assert(repositions==216);
    std::printf("PASS %d walks from B to A, %.2f to %.2f m. ",repositions,shortestBack*.01,longestBack*.01);
    std::printf("PASS 216 ramp walks, 9 rejected, %.2f to %.2f m per stop. ",minAccess*.01,maxAccess*.01);
    std::printf("PASS 36 six-ticket returns, %d transitions, 10 rejected walks, %.2f to %.2f m per test.\n",
                transitions,lo*.01,hi*.01);
}
