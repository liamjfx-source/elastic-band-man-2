#include "AlpineRun.h"
#include "RailJourneys.h"
#ifdef EBM_SURVEY
#include "RailData.h"
#endif
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using namespace EBMAlpine;
namespace
{
std::uint64_t assertions = 0;
void require(bool condition,int line)
{
    ++assertions;
    if (!condition)
    {
        std::cerr<<"Rail service invariant failed at "<<line<<"\n";
        std::exit(2);
    }
}
#define VERIFY(e) require(static_cast<bool>(e),__LINE__)
bool near(double a,double b,double tolerance=1.e-6){return std::abs(a-b)<=tolerance;}

Line fixture()
{
    Line line;
    std::vector<Position> path;
    for (int i=0;i<=1880;++i)
        path.push_back({-350000.+i*490., 9000.*std::sin(.005*i), -120000.+i*80.});
    VERIFY(line.assign(path,{10,350,810,1294,1578,1870}));
    return line;
}

void completeGraph(const Line& line)
{
    using namespace EBMRailJourneys;
    Service train;
    int balance=Budget;
    VERIFY(train.start(line));
    VERIFY(train.board(0,5,balance,true,true)==Result::Accepted);
    VERIFY(train.exit(balance,true)==Result::Accepted && balance==Budget);
    for(int i=0;i<TripCount;++i)
    {
        const int a=Tour[i],b=Tour[i+1];
        VERIFY(train.station()==a && !train.riding());
        VERIFY(train.waitFor(a,b,true)==Result::Accepted);
        VERIFY(train.board(a,b,balance,true,true)==Result::Accepted);
        VERIFY(train.skip()==Result::Accepted && train.requestedExit());
        if(i==0)
        {
            const auto n=train.arrivals();
            VERIFY(train.exit(balance,false)==Result::Unsafe);
            train.advance(120.);
            VERIFY(train.held() && train.arrivals()==n && train.station()==b);
        }
        VERIFY(train.exit(balance,true)==Result::Accepted);
        VERIFY(balance==Budget-(i+1)*Service::Ticket);
        train.advance(.22);
    }
    VERIFY(train.waitFor(0,5,true)==Result::Accepted);
    VERIFY(train.board(0,5,balance,true,true)==Result::Accepted);
    train.advance(train.secondsToNextOpen()+.01);
    VERIFY(train.station()==1 && train.target()==5 && train.doorsOpen());
    VERIFY(train.exit(balance,true)==Result::Accepted && balance==Service::Ticket);
    VERIFY(train.waitFor(1,0,true)==Result::Accepted);
    VERIFY(train.board(1,0,balance,true,true)==Result::Accepted);
    VERIFY(train.skip()==Result::Accepted && train.exit(balance,true)==Result::Accepted);
    VERIFY(balance==0 && train.waitFor(0,5,true)==Result::Accepted);
    VERIFY(train.board(0,5,balance,true,true)==Result::InsufficientFunds);
    VERIFY(!train.riding() && train.station()==0 && balance==0);
    std::cout<<"Continuous 30-pair tour, refund, held platform, early exit and no funds PASS\n";
}

void checkInvalid()
{
    Line empty;
    Service train;
    int money=5;
    VERIFY(!train.start(empty));
    VERIFY(!train.ready());
    VERIFY(train.board(0,5,money,true,true)==Result::Unavailable);
    VERIFY(train.exit(money,true)==Result::Unavailable);
    VERIFY(train.waitFor(0,5,true)==Result::Unavailable);
    VERIFY(train.skip()==Result::Unavailable);
    VERIFY(money==5);
    auto ref=fixture();
    auto pts=ref.vertices;
    std::array<int,6> stops=ref.index;
    const auto expectBad=[&]{Line bad;VERIFY(!bad.assign(pts,stops));};
    stops[1]=0;expectBad();
    stops[1]=stops[2];expectBad();
    stops=ref.index;stops[5]=static_cast<int>(pts.size());expectBad();
    stops=ref.index;stops[5]=static_cast<int>(pts.size())-2;expectBad();
    stops=ref.index;
    pts[20]=pts[19];expectBad();
    pts[20]=ref.vertices[20];pts[20].z+=140;expectBad();
    pts[20].x=std::numeric_limits<double>::quiet_NaN();expectBad();
    pts[20]=ref.vertices[20];pts[20].x+=10000;expectBad();
    VERIFY(!empty.assign({},{}));
    VERIFY(empty.at(0.).length()==0.);
}

void auditStops(const Line& track)
{
    for(int s=0;s<6;++s)
    {
        auto stop=track.station(s);
        VERIFY((stop.point-track.at(track.stop[s])).length()<.01);
        const auto e=stop.platform(485.,360.);
        const auto door=stop.platform(485.,132.5);
        VERIFY(near((door-e).length(),227.5));
        VERIFY(near(e.z,door.z));
        VERIFY(std::abs(stop.pitch)<12.);
        for(bool half:{true,false})
        {
            auto body=track.coach(track.stop[s],half);
            VERIFY(body.point.finite());
            VERIFY((body.point-stop.point).length()<.001);
#ifdef EBM_SURVEY
            const auto threshold=body.platform(half ? 485.:-485.,132.5);
            const auto edge=stop.platform(half ? 485.:-485.,165.);
            VERIFY((edge-threshold).length()<39.);
            VERIFY((edge-threshold).length()>26.);
            VERIFY(std::abs(edge.z-threshold.z)<2.);
#endif
        }
    }
    VERIFY(near((track.at(-1.)-track.vertices.front()).length(),0.));
    VERIFY(near((track.at(track.arc.back()+1)-track.vertices.back()).length(),0.));
}

void safety(const Line& track)
{
    Service train;
    VERIFY(train.start(track));
    int pounds=0;
    VERIFY(train.board(0,1,pounds,true,true)==Result::InsufficientFunds);
    VERIFY(train.board(0,1,pounds,false,true)==Result::NoPlatform);
    VERIFY(train.board(0,1,pounds,true,false)==Result::Unsafe);
    VERIFY(train.board(0,0,pounds,true,true)==Result::BadDestination);
    VERIFY(train.board(-1,0,pounds,true,true)==Result::BadDestination);
    VERIFY(train.board(0,6,pounds,true,true)==Result::BadDestination);
    VERIFY(train.board(1,2,pounds,true,true)==Result::WrongStop);
    VERIFY(train.exit(pounds,true)==Result::OffTrain);
    VERIFY(train.skip()==Result::OffTrain);
    VERIFY(train.waitFor(1,2,false)==Result::NoPlatform);
    VERIFY(train.waitFor(1,1,true)==Result::BadDestination);
    VERIFY(pounds==0);
    pounds=5;
    train.advance(-5.);
    train.advance(std::numeric_limits<double>::infinity());
    train.advance(std::numeric_limits<double>::quiet_NaN());
    train.advance(1000000000.);
    VERIFY(near(train.remaining(),Schedule::Turn));
    train.threshold(true);
    train.advance(600.);
    VERIFY(train.held() && train.station()==0 && train.doorsOpen());
    VERIFY(train.board(0,5,pounds,true,true)==Result::Unsafe);
    VERIFY(train.waitFor(0,5,true)==Result::Unsafe);
    train.threshold(false);
    train.advance(train.remaining()+.4);
    VERIFY(train.phase()==Phase::Closing);
    const double before=train.door();
    train.threshold(true);
    VERIFY(near(train.door(),before));
    train.advance(50.);
    VERIFY(train.doorsOpen() && train.station()==0 && train.arrivals()==0);
    train.threshold(false);
    train.advance(train.remaining()-.001);
    VERIFY(train.board(0,5,pounds,true,true)==Result::Accepted);
    VERIFY(pounds==3 && train.remaining()>=3.);
    VERIFY(train.exit(pounds,false)==Result::Unsafe);
    VERIFY(pounds==3 && train.riding());
    VERIFY(train.exit(pounds,true)==Result::Accepted);
    VERIFY(pounds==5 && !train.riding());
    VERIFY(train.board(0,4,pounds,true,true)==Result::Accepted);
    VERIFY(train.board(0,4,pounds,true,true)==Result::Riding);
    VERIFY(train.waitFor(3,4,true)==Result::Riding);
    VERIFY(pounds==3);
    train.advance(train.remaining()+.25);
    VERIFY(train.exit(pounds,true)==Result::DoorsShut);
    train.advance(45.);
    VERIFY(train.phase()==Phase::Moving && train.velocity()>0.);
    train.threshold(true);
    VERIFY(train.door()==0. && train.skip()==Result::Unsafe);
    train.threshold(false);
    VERIFY(train.exit(pounds,true)==Result::DoorsShut);
    train.advance(train.secondsToNextOpen()+.01);
    VERIFY(train.station()==1 && train.doorsOpen() && train.next()==2);
    VERIFY(!train.requestedExit());
    VERIFY(train.exit(pounds,true)==Result::Accepted);
    VERIFY(pounds==3 && !train.riding());
    VERIFY(train.board(1,0,pounds,true,true)==Result::WrongDirection);
    train.advance(train.remaining()+.5);
    VERIFY(train.board(1,2,pounds,true,true)==Result::DoorsShut);
    VERIFY(pounds==3);
}

void tickets(const Line& track)
{
    int count=0;
    Service train;
    VERIFY(train.start(track));
    for(int a=0;a<6;++a)
    for(int b=0;b<6;++b)
    {
        if (a==b) continue;
        int balance=4;
        VERIFY(train.waitFor(a,b,true)==Result::Accepted);
        auto prior=train.arrivals();
        VERIFY(train.serves(a,b));
        VERIFY(train.station()==a && train.velocity()==0. && train.door()==1.);
        VERIFY(train.board(a,b,balance,true,true)==Result::Accepted);
        VERIFY(train.boardedAt()==a && train.target()==b && balance==2);
        if (a%2) train.advance(35.);
        VERIFY(train.skip()==Result::Accepted);
        VERIFY(train.arrivals()-prior==static_cast<unsigned>(std::abs(a-b)));
        VERIFY(train.station()==b && train.velocity()==0. && train.requestedExit());
        VERIFY(train.exit(balance,false)==Result::Unsafe);
        train.advance(10000.);
        VERIFY(train.station()==b && train.door()==1. && train.held());
        VERIFY(train.exit(balance,true)==Result::Accepted);
        VERIFY(train.exit(balance,true)==Result::OffTrain);
        VERIFY(!train.riding() && balance==2);
        ++count;
    }
    std::cout<<count<<" ordered ticket pairs, fail-closed exit and skip verified\n";
}

void journey(const Line& line,double hz,bool variable)
{
    Service t;
    VERIFY(t.start(line));
    int money=4;
    std::mt19937 generator(104);
    std::uniform_real_distribution<double> jitter(.001, .18);
    double total=0., peak=0., maxAccel=0.;
    for(int pass=0; pass<2;++pass)
    {
        const int from=pass==0 ? 0:5;
        const int to=pass==0 ? 5:0;
        const int dir=(pass==0 ? 1:-1);
        VERIFY(t.board(from,to,money,true,true)==Result::Accepted);
        t.advance(t.remaining());
        VERIFY(t.phase()==Phase::Closing);
        double clock=0.;
        while (!t.requestedExit())
        {
            const double dt=variable ? jitter(generator) : 1./hz;
            const double old=t.distance();
            const double v=t.velocity();
            const double d=t.door();
            const auto oldCount=t.arrivals();
            const int s=t.station();
            t.advance(dt);
            VERIFY(t.door()>=0. && t.door()<=1.);
            VERIFY(std::abs(t.door()-d)<=dt*.94+1.e-6);
            VERIFY(dir*(t.distance()-old)>=-1.e-5);
            VERIFY(std::abs(t.velocity())<= (dir>0?Schedule::MaxUp:Schedule::MaxDown)+1.e-6);
            VERIFY(t.door()==0. || t.velocity()==0.);
            VERIFY(t.velocity()==0. || t.phase()==Phase::Moving);
            VERIFY(t.station()==s || t.station()==s+dir);
            VERIFY(line.at(t.distance()).finite());
            maxAccel=std::max(maxAccel,std::abs(v-t.velocity())/dt);
            if (t.arrivals()!=oldCount)
                VERIFY(t.doorsOpen() && t.distance()==line.stop[t.station()]);
            total+=std::abs(t.distance()-old);
            peak=std::max(peak,std::abs(t.velocity()));
            clock+=dt;
            VERIFY(clock<2600.);
        }
        VERIFY(near(clock,1980.,variable ? .181 : 1./hz+.00001));
        VERIFY(t.exit(money,true)==Result::Accepted);
        VERIFY(t.way()==-dir);
    }
    VERIFY(t.arrivals()==10 && t.station()==0 && money==0);
    VERIFY(near(total,2.*(line.stop.back()-line.stop.front()),.01));
    VERIFY(maxAccel<80.);
    std::cout<<(variable ? "hitch mix":std::to_string(static_cast<int>(hz))+" Hz")
             <<" | round trip "<<total/100000.<<" km | peak "<<peak*.036
             <<" km/h | peak acceleration "<<maxAccel/100.<<" m/s^2 | GBP "<<4-money<<"\n";
}
}

int main()
{
    checkInvalid();
#ifdef EBM_SURVEY
    auto line=EBMRailData::makeLine();
    std::cout<<"Gornergrat R48 | profiled route\n";
#else
    auto line=fixture();
    std::cout<<"Synthetic six-stop fixture\n";
#endif
    VERIFY(line.ready);
    auditStops(line);
    safety(line);
    tickets(line);
    completeGraph(line);
    for(double hz:{10.,30.,60.,120.}) journey(line,hz,false);
    journey(line,0.,true);
    std::cout<<"PASS | "<<assertions<<" portable checks\n";
}
