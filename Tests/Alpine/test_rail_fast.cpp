#include "RailData.h"
#include "RailProtection.h"
#include "RailTimetable.h"
#include "RailVista.h"
#include "R48LinkState.h"
#include "R48RouteUI.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

namespace
{
using namespace EBMAlpine;
using Clock=std::chrono::steady_clock;
constexpr double Rate=5.,Ride=456.8,Turn=24.,Dwell=15.,Stroke=1.6;
constexpr auto Preview=Pace::Preview5;
double now()
{
    return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}
bool close(double a,double b,double tolerance=1.e-6)
{
    return std::abs(a-b)<tolerance;
}
double call(const Line& track,int from,int to,double rate=Rate)
{
    const double share=std::abs(track.stop[to]-track.stop[from])/(track.stop.back()-track.stop.front());
    const int legs=std::abs(to-from);
    // Independent of Service::remaining, Schedule::leg and the forecast.
    // 1,980 s less 60 s intermediate dwell and 16 s door cycles leaves
    // 1,904 s, including five 12 second speed ramps.
    return (share*1844.+legs*12.)/rate+legs*(2.*Stroke)+(legs-1)*Dwell;
}
int ticks(double remaining)
{
    return static_cast<int>(std::ceil(remaining-1.e-7));
}

void repeat(const Line& track,int hz,bool wall)
{
    Service train;
    assert(train.start(track,Preview));
    int money=12;
    EBMRailProtection::Signal signal;
    int frames=0,arrivals=0;
    const double start=wall?now():0.;
    double clock=start;
    for(int from:{0,5})
    {
        const int way=from==0?1:-1;
        const int to=5-from;
        const double begin=clock+Turn;
        assert(close(train.remaining(),Turn));
        assert(train.board(from,to,money,true,true)==Result::Accepted);
        EBMRailTimetable::Audit real;
        real.enabled=true;
        assert(!real.arm(train,clock));
        int target=from+way;
        double due=call(track,from,target);
        double last=train.distance();
        while(!train.requestedExit())
        {
            if(wall)std::this_thread::sleep_for(std::chrono::milliseconds(16));
            const double dt=wall?now()-clock:(hz>0?1./hz:.002+.001*(frames%121));
            assert(dt>0. && dt<.50);
            clock+=dt;
            ++frames;
            train.threshold(false);
            signal.update(train,track,{},dt);
            const double elapsed=clock-begin;
            const double delta=(train.distance()-last)*way;
            assert(delta>=-1.e-6 && delta<=Rate*dt*(way>0?Schedule::MaxUp:Schedule::MaxDown)+1.e-4);
            last=train.distance();
            assert(!signal.warning && (!train.door() || train.velocity()==0.));
            assert(train.riding() && train.target()==to && train.boardedAt()==from);
            const double eta=EBMRailBoards::untilDestination(train,track);
            assert(close(eta,std::max(0.,Ride-elapsed),2.e-5));
            assert(elapsed<Ride+.50);
            if(train.arrivals()!=static_cast<std::uint64_t>(arrivals))
            {
                ++arrivals;
                assert(train.arrivals()==static_cast<std::uint64_t>(arrivals) && train.station()==target);
                assert(train.doorsOpen() && close(train.distance(),track.stop[target]));
                assert(train.velocity()==0. && elapsed>=due-.00001 && elapsed<=due+dt+.00001);
                if(wall || hz==60)
                {
                    std::printf("Preview call %d station %d expected %.6f observed %.6f step %.6f m %.3f cash %d\n",
                                arrivals,target,due,elapsed,dt,train.fromFirstStation()*.01,money);
                    std::fflush(stdout);
                }
                if(target==to)break;
                target+=way;
                due=call(track,from,target);
            }
            assert(close(train.secondsToNextOpen(),due-elapsed,2.e-5));
            if(train.phase()==Phase::Moving)
            {
                const auto board=EBMRailBoards::read(train);
                assert(board.station==target && board.state==EBMRailBoards::State::Next);
                assert(std::abs(board.seconds-(due-elapsed))<=1.000001);
            }
            if(frames%61==0)
            {
                const auto notice=EBMRailPlatforms::departure(train,to,false);
                if(train.station()!=to)assert(notice.state==EBMRailPlatforms::State::Due &&
                                               std::abs(notice.seconds-eta)<=1.000001);
            }
            if(wall && frames%1200==0)
            {
                std::printf("Preview sample wall %.6f travel %.6f eta %.6f m %.3f\n",
                            clock-start,elapsed,eta,train.fromFirstStation()*.01);
                std::fflush(stdout);
            }
        }
        assert(train.requestedExit() && train.exit(money,true)==Result::Accepted);
    }
    const double total=clock-start;
    assert(money==8 && arrivals==10 && train.station()==0);
    assert(total>=961.6-.0001 && total<962.6);
    if(wall || hz==60)
        std::printf("%s preview PASS frames %d total %.6f calls %d paid 4 cash %d\n",
                    wall?"Measured portable":"Simulated",frames,total,arrivals,money);
}

void tickets(const Line& line)
{
    Service train;
    assert(!train.start(line,static_cast<Pace>(255)));
    int pairs=0,views=0;
    for(int from=0;from<6;++from)for(int to=0;to<6;++to)
    {
        if(from==to)continue;
        ++pairs;
        int cash=12;
        assert(train.start(line,Preview) && train.motionRate()==5.);
        const auto eta=EBMRailTickets::quote(train,line,from,to);
        const double total=call(line,from,to);
        const double waiting=from==0?0.:(to>from?Turn+call(line,0,from):
                            from==5?Turn+Ride:2.*Turn+Ride+call(line,5,from));
        const double dwell=from==5 || from==0 ? Turn:Dwell;
        assert(eta.available() && close(eta.ride,total) && close(eta.board,waiting) &&
               close(eta.closes,waiting+dwell));
        const R48RouteUI::Visit page{from,to,cash,false,{}};
        assert(R48RouteUI::detail(train,line,page,to)=="Ride "+R48RouteUI::time(total));
        const auto platform=EBMRailPlatforms::departure(train,from,false);
        assert(platform.seconds==ticks(from==0?Turn:Turn+call(line,0,from)));
        assert(train.waitFor(from,to,true)==Result::Accepted);
        assert(train.board(from,to,cash,true,true)==Result::Accepted);
        assert(cash==10 && close(EBMRailBoards::untilDestination(train,line),total+dwell));
        const R48RouteUI::Visit onBoard{-1,to,cash,false,{}};
        assert(R48RouteUI::detail(train,line,onBoard,to)=="In "+R48RouteUI::time(total+dwell));
        Service copy=train;
        assert(copy.exit(cash,true)==Result::Accepted && cash==12);
        cash=10;
        copy=train;
        assert(copy.skip()==Result::Accepted && copy.requestedExit() && copy.pace()==Preview);
        copy=train;
        assert(copy.nextCall()==Result::Accepted && copy.station()==from+(to>from?1:-1));
        copy=train;
        int active=-1;
        const auto offer=EBMRailVista::offer(copy,line,active);
        if(offer.action==EBMRailVista::Action::Seek)
        {
            assert(EBMRailVista::apply(copy,line,active,offer));
            assert(EBMRailVista::watching(copy,active) && copy.pace()==Preview);
            ++views;
        }
        train.advance(dwell+.50);
        const double gap=train.door();
        assert(train.phase()==Phase::Closing && gap>.5);
        copy=train;
        copy.threshold(true);
        assert(copy.phase()==Phase::Opening && close(copy.door(),gap));
        copy.advance(.55);
        assert(copy.held() && copy.doorsOpen());
        copy.threshold(false);
        assert(!copy.held() && close(copy.remaining(),dwell));
        train.advance(Stroke-.5+.20);
        assert(train.phase()==Phase::Moving && train.door()==0.);
        const auto next=train.next();
        const auto real=Schedule::leg(std::abs(line.stop[from]-line.stop[next]),
                                      line.stop.back()-line.stop.front(),train.way());
        assert(close(std::abs(train.distance()-line.stop[from]),real.evaluate(1.).distance));
        assert(close(std::abs(train.velocity()),real.evaluate(1.).speed));
        train.advance(train.remaining()-.02);
        train.advance(.42); // 20 ms of travel, then 0.4 s of opening.
        assert(train.phase()==Phase::Opening && close(train.door(),.15625));
        assert(close(train.remaining(),1.2) && train.velocity()==0.);
        const double left=EBMRailBoards::untilDestination(train,line);
        train.advance(left+.001);
        assert(train.requestedExit() && train.exit(cash,true)==Result::Accepted && cash==10);
        assert(train.start(line) && train.pace()==Pace::Timetable && train.motionRate()==1.);
        assert(close(EBMRailTickets::quote(train,line,from,to).ride,call(line,from,to,1.)));
    }
    assert(pairs==30 && views>0);
    std::printf("PASS %d pairs, %d Matterhorn seeks, recovery, tickets, doors, forecasts and nominal reset.\n",pairs,views);
}
void village(const Line& track)
{
    using R48Transfer::Gate;
    R48Transfer::Session shuttle;
    Service service;
    int cash=0;
    bool compact=false;
    assert(service.start(track,Preview));
    assert(shuttle.land(Gate::Hire,true) && shuttle.transfer(Gate::Hire,true));
    assert(shuttle.arrive(cash,service,compact) && cash==12);
    assert(shuttle.back(0,false,true,cash,service,true));
    assert(shuttle.land(Gate::Hire,true));
    shuttle.advance(50.);
    auto sign=shuttle.departure();
    assert(close(sign.Opens,911.6) && close(sign.Closes,935.6));
    assert(shuttle.transfer(Gate::Outside,true));
    assert(service.start(track,Preview) && shuttle.arrive(cash,service,compact));
    assert(service.pace()==Preview && compact && service.phase()==Phase::Moving);
    assert(close(EBMRailTickets::quote(service,track,0,5).board,911.6));
    service.advance(911.7);
    assert(service.serves(0,5) && service.arrivals()==10 && close(service.remaining(),23.9));
}
}

int main(int argc,char** argv)
{
    const auto line=EBMRailData::makeLine();
    assert(line.ready);
    if(argc==2 && !std::strcmp(argv[1],"--wall"))
    {
        repeat(line,0,true);
        return 0;
    }
    if(argc!=1)return 2;
    tickets(line);
    village(line);
    for(int hz:{0,10,24,30,60,120,240})repeat(line,hz,false);
    std::puts("PASS seven return simulations at 5x travel including variable steps and High Ridge handoff.");
}
