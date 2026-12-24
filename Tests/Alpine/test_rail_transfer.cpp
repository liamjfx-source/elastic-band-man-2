#include "R48LinkState.h"
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace R48Transfer;

void testPurse(const EBMAlpine::Line& Line,Gate GateName)
{
    Session Travel;
    int Balance=12;
    EBMAlpine::Service Train;
    bool Small=false;
    assert(Train.start(Line));
    const EBMRailTickets::HomeTicket Ticket{true,-1};
    assert(!Travel.arrive(Balance,Train,Small) && !Travel.transfer(GateName,true));
    assert(!Travel.land(Gate::Outside,true) && !Travel.land(Gate::Hire,false));
    assert(Travel.land(Gate::Hire,true));
    for(int turn=1;turn<=3;++turn)
    {
        assert(!Travel.transfer(Gate::Neither,true));
        assert(!Travel.transfer(GateName,false));
        assert(Travel.transfer(GateName,true));
        assert(!Travel.transfer(GateName,true) && !Travel.land(GateName,true));
        assert(Train.start(Line));
        assert(Travel.arrive(Balance,Train,Small));
        assert(Balance==12-4*(turn-1));
        assert(!Travel.arrive(Balance,Train,Small) && !Travel.transfer(GateName,true));
        assert(Train.arrivals()==static_cast<unsigned>((turn-1)*10) && Small==(turn%2==0));
        using Decision=EBMAlpine::Result;
        for(int stop:{5,0})
        {
            const int from=5-stop;
            assert(Ticket.offer(from,stop,Balance)==EBMRailTickets::Offer::Buy);
            assert(Ticket.board(Train,from,stop,Balance,true,true)==Decision::Accepted);
            assert(!Travel.back(from,true,true,Balance,Train,turn%2!=0));
            assert(Train.skip()==Decision::Accepted && Train.station()==stop);
            assert(!Travel.back(stop,true,false,Balance,Train,turn%2!=0));
            assert(Train.exit(Balance,true)==Decision::Accepted);
            if(stop==5)assert(!Travel.back(stop,false,true,Balance,Train,turn%2!=0));
        }
        assert(!Travel.back(0,false,false,Balance,Train,turn%2!=0) && !Travel.back(0,false,true,Travel.Wallet+2,Train,turn%2!=0));
        assert(Travel.back(0,false,true,Balance,Train,turn%2!=0));
        assert(!Travel.back(0,false,true,Balance,Train,turn%2!=0));
        assert(!Travel.land(GateName==Gate::Outside?Gate::Hire:Gate::Outside,true));
        assert(Travel.land(GateName,true) && Travel.Wallet==12-turn*4 && Travel.Returns==turn);
    }
    assert(Travel.transfer(GateName,true));
    Balance=12;
    assert(Travel.arrive(Balance,Train,Small) && Balance==0);
    assert(Ticket.offer(5,0,Balance)==EBMRailTickets::Offer::Empty && Travel.back(0,false,true,0,Train,false));
    assert(Travel.land(GateName,true));
}

// The status just before departure must survive two map loads at every
// point in a return journey. Compare to a continuously running train and
// separately to the ticket calculator's prediction of its next service.
void testContinuity(const EBMAlpine::Line& Line)
{
    EBMAlpine::Service Reference;
    using Decision=EBMAlpine::Result;
    assert(Reference.start(Line));
    assert(Line.stop.front()>3200. && Line.stop.front()<3300.);
    assert(Reference.fromFirstStation()==0. && Reference.distance()>0.);
    for(int tick=0;tick<=16032;++tick)
    {
        Session Trip;
        int cash=12;
        bool small=false;
        auto Loaded=Reference;
        assert(Trip.land(Gate::Hire,true));
        Trip.advance(999.);
        assert(!Trip.AwayTrain.ready() && Trip.AwaySeconds==0. && Trip.departure().boarding());
        assert(Trip.transfer(Gate::Hire,true) && Trip.arrive(cash,Loaded,small));
        assert(!small && cash==12);
        const bool choice=tick%2==0;
        assert(Trip.back(0,false,true,10,Loaded,choice));
        // No stale time from load, pause, travel or invalid inputs.
        Trip.advance(71.);
        assert(Trip.AwaySeconds==0. && Trip.departure().Opens<0.);
        assert(Trip.land(Gate::Hire,true));
        for(double dt:{-1.,0.,86401.,std::numeric_limits<double>::infinity(),
                       std::numeric_limits<double>::quiet_NaN()})Trip.advance(dt);
        assert(Trip.AwaySeconds==0.);
        auto Expected=Reference;
        // Keep some samples on the exact quarter-second boundary.
        const double elapsed=tick%3==0?0.:tick%3==1?30.:999.625;
        for(int step=0;step<8;++step)Trip.advance(elapsed*.125);
        Expected.advance(elapsed);
        const auto Quote=EBMRailTickets::quote(Expected,Line,0,5);
        const auto Display=Trip.departure();
        assert(Trip.AwaySeconds==elapsed && Quote.available() && Display.Opens>=0.);
        assert(std::abs(Quote.board-Display.Opens)<1.e-6 && std::abs(Quote.closes-Display.Closes)<1.e-6);
        assert(Display.boarding()==Expected.serves(0,5));
        assert(Trip.transfer(Gate::Outside,true));
        Trip.advance(103.);
        EBMAlpine::Service New;
        assert(!Trip.arrive(cash,New,small) && cash==12 && !small);
        assert(New.start(Line) && Trip.arrive(cash,New,small));
        assert(cash==10 && small==choice && !Trip.AwayTrain.ready());
        assert(std::abs(New.fromFirstStation()-(Expected.distance()-Line.stop.front()))<1.e-5);
        assert(New.station()==Expected.station() && New.phase()==Expected.phase() &&
               New.way()==Expected.way() && New.arrivals()==Expected.arrivals() &&
               std::abs(New.remaining()-Expected.remaining())<1.e-6 &&
               std::abs(New.distance()-Expected.distance())<1.e-5 &&
               std::abs(New.door()-Expected.door())<1.e-6 &&
               std::abs(New.velocity()-Expected.velocity())<1.e-6);
        assert(New.waitFor(0,5,true)==Decision::Accepted && New.serves(0,5));
        assert(New.board(0,5,cash,true,true)==Decision::Accepted && cash==8);
        assert(!Trip.back(0,false,true,8,New,true));
        Reference.advance(.25);
    }
}

// Feed measurements from the running service to the independent
// acceptance parser. No Unreal actor or synthetic floor is involved.
void readings(const EBMAlpine::Line& Line)
{
    using Decision=EBMAlpine::Result;
    Session Trip;
    assert(Trip.land(Gate::Hire,true));
    for(double elapsed:{0.,30.009,39.502})
    {
        Trip.advance(elapsed);
        const auto Departure=Trip.departure();
        assert(Trip.transfer(Gate::Hire,true));
        std::printf("EBM_R48_LINK DEPART gate=hire money=%d next=%.3f\n",Trip.Wallet,Departure.Opens);
        int cash=-1;
        bool small=false;
        EBMAlpine::Service Train;
        EBMRailTickets::HomeTicket Ticket{true,-1};
        assert(Train.start(Line) && Trip.arrive(cash,Train,small));
        std::printf("EBM_R48_LINK ARRIVE stop=0 money=%d visit=%d away=%.3f calls=%llu cm=%.2f speed=%.3f small=%d\n",
                    cash,Trip.Returns+1,Trip.AwaySeconds,static_cast<unsigned long long>(Train.arrivals()),
                    Train.fromFirstStation(),Train.velocity(),small?1:0);
        for(int dest:{5,0})
        {
            assert(Train.waitFor(5-dest,dest,true)==Decision::Accepted);
            assert(Ticket.board(Train,5-dest,dest,cash,true,true)==Decision::Accepted);
            assert(Train.skip()==Decision::Accepted);
            assert(Ticket.leave(Train,cash,true)==Decision::Accepted);
        }
        Train.advance(.6);
        small=!small;
        assert(Trip.back(0,false,true,cash,Train,small));
        std::printf("EBM_R48_LINK BACK gate=hire money=%d calls=%llu remaining=%.6f small=%d\n",
                    cash,static_cast<unsigned long long>(Train.arrivals()),Train.remaining(),small?1:0);
        assert(Trip.land(Gate::Hire,true));
    }
    assert(Trip.Wallet==0 && Trip.Returns==3 && Trip.AwayTrain.arrivals()==50);
}

void testLanding()
{
    Landing L;
    using Status=Support;
    assert(L.sample(0.,.01,true,0.,true)==Status::Failed);
    // Cold spawn at 95 s. A further long first tick still supplies just
    // one sample and cannot complete the gate by elapsed time alone.
    L.begin(95.);
    assert(L.sample(135.,40.,true,0.,true)==Status::Waiting);
    assert(L.Samples==1 && L.Settled==1 && L.Active==.25);
    for(int n=0;n<3;++n)assert(L.sample(135.1+.1*n,.1,true,0.,true)==Status::Waiting);
    assert(L.sample(135.4,.1,false,0.,true)==Status::Waiting && !L.Settled);
    assert(L.sample(135.5,.1,true,2.01,true)==Status::Waiting && !L.Settled);
    assert(L.sample(135.6,.1,true,0.,false)==Status::Waiting && !L.Settled);
    assert(L.sample(135.7,0.,true,0.,true)==Status::Waiting && !L.Settled);
    for(int n=0;n<4;++n)assert(L.sample(136.+.1*n,.1,true,2.,true)==Status::Waiting);
    assert(L.sample(136.4,.1,true,0.,true)==Status::Grounded && L.Settled==5);
    L.begin(300.);
    assert(!L.Settled && !L.Active && !L.Samples);
    for(int i=0;i<60;++i)assert(L.sample(300.+i*.25,.25,false,0.,true)==Status::Waiting);
    assert(L.sample(315.1,.1,true,0.,true)==Status::Failed);
    L.begin(400.);
    assert(L.sample(550.01,1.,true,0.,true)==Status::Failed);
    L.begin(650.);
    assert(L.sample(649.,.01,true,0.,true)==Status::Failed);
    assert(L.sample(651.,.01,true,std::numeric_limits<double>::quiet_NaN(),true)==Status::Failed);
    assert(L.sample(652.,-.1,true,0.,true)==Status::Failed);
}

void testTap()
{
    int scenarios=0,activations=0;
    constexpr Button None=Button::None;
    const double nan=std::numeric_limits<double>::quiet_NaN();
    Tap entry;
    assert(Card{}.scale()==0.);
    for(int w:{240,320,360,375,390,414,480,640,768,1024,1280,1366,1440,1920,2560,3840})
    for(int h:{180,240,320,360,480,568,640,720,768,810,900,1080,1440,2160})
    for(bool atlas:{false,true})
    for(Gate gate:{Gate::Neither,Gate::Hire,Gate::Outside})
    {
        const Card shown{w,h,gate,atlas};
        const double u=shown.scale();
        assert(u>0. && (Card::Width+2.*Card::Margin)*u<=w+.001 &&
               (Card::Height+2.*Card::Margin)*u<=h+.001);
        for(bool touch:{false,true})
        for(bool map:{false,true})
        {
            const auto rect=map?Card::Atlas:Card::Ride;
            const double x=(Card::Margin+rect.X+rect.W*.5)*u,y=(Card::Margin+rect.Y+rect.H*.5)*u;
            const auto want=map?(atlas?Button::Map:None):(gate==Gate::Neither?None:Button::Transfer);
            assert(shown.hit(x,y)==want && shown.hit(x,nan)==None && shown.hit(-1.,y)==None);
            for(double dx:{-.49,0.,.49})
            for(double dy:{-.49,0.,.49})
                assert(shown.hit(x+dx*rect.W*u,y+dy*rect.H*u)==want);
            assert(shown.hit(x-.501*rect.W*u,y)==None && shown.hit(x+.501*rect.W*u,y)==None);
            const Tap::Sample idle{x,y,30.,false,false,false,false};
            const Tap::Sample press{x,y,30.01,touch,true,true,false};
            const Tap::Sample end{x,y,30.12,touch,false,false,true};
            entry.hide();
            assert(entry.read(shown,press)==None);
            entry.draw(shown,30.);
            assert(entry.read(shown,press)==None && entry.read(shown,end)==None); // inherited hold
            assert(entry.read(shown,idle)==None && entry.read(shown,press)==None);
            assert(entry.Held==want);
            assert(entry.read(shown,{x+u*3.,y,30.04,touch,false,true,false})==None);
            entry.draw(shown,30.10);
            assert(entry.read(shown,end)==want);
            assert(entry.read(shown,end)==None && entry.Held==None);
            entry.draw(shown,30.);
            assert(entry.read(shown,idle)==None && entry.read(shown,{x,y,30.01,touch,true,false,true})==want);
            ++scenarios;
            if(want==None)continue;
            activations+=2;
            const auto arm=[&]()
            {
                entry.hide();
                entry.draw(shown,30.);
                assert(entry.read(shown,idle)==None && entry.read(shown,press)==None && entry.Held==want);
            };
            auto other=shown;
            other.Where=gate==Gate::Outside?Gate::Hire:Gate::Outside;
            arm();
            assert(entry.read(other,end)==None);
            arm();
            entry.draw(other,30.06);
            entry.draw(shown,30.07);
            assert(entry.read(shown,end)==None);
            arm();
            other=shown;
            other.PixelsX++;
            assert(entry.read(other,end)==None);
            arm();
            entry.hide();
            assert(entry.read(shown,end)==None);
            arm();
            entry.cancel();
            assert(entry.read(shown,end)==None);
            arm();
            assert(entry.read(shown,{x+19.*u,y,30.06,touch,false,true,false})==None);
            assert(entry.read(shown,end)==None);
            arm();
            assert(entry.read(shown,{x,y,30.08,!touch,false,false,true})==None);
            arm();
            assert(entry.read(shown,{x,y,31.,touch,false,false,true})==None);
            arm();
            for(int i=1;i<=5;++i)entry.draw(shown,30.+i*.31);
            assert(entry.read(shown,{x,y,31.56,touch,false,false,true})==None);
            arm();
            assert(entry.read(shown,{x,nan,30.1,touch,false,false,true})==None);
            arm();
            assert(entry.read(shown,{x,y,nan,touch,false,false,true})==None);
            arm();
            assert(entry.read(shown,{x,y,30.,touch,false,false,true})==None);
            arm();
            assert(entry.read(shown,{x,y,30.1,touch,false,false,false})==None);
            assert(entry.read(shown,end)==None);
            arm();
            assert(entry.read(shown,{x,y,30.1,touch,true,true,false})==None && entry.read(shown,end)==None);
            arm();
            assert(entry.read(shown,{x,165.*u,30.08,touch,false,true,false})==None);
            assert(entry.read(shown,end)==None);
        }
    }
    std::printf("PASS %d village card scenarios, %d releases, 15 invalid sequences per active button. ",scenarios,activations);
}

void testGates()
{
    Route Q;
    assert(location(Q,{})==Gate::Neither);
    assert(Q.add({4838.,59047.,2096.59}));
    for(int n=1;n<=8;++n)assert(Q.add({4838.,59047.-n*25.,2096.59-4.*n}));
    for(int n=1;n<=14;++n)assert(Q.add({4838.+n*100.,58847.,2064.59}));
    assert(Q.begin());
    const Point Start=Q.Path[0],End=Q.Path[Q.Count-1];
    assert(location(Q,Start)==Gate::Hire && location(Q,End)==Gate::Outside);
    assert(location(Q,{Start.X,Start.Y,Start.Z+46.})==Gate::Neither);
    assert(location(Q,{End.X+136.,End.Y,End.Z})==Gate::Neither);
    assert(location(Q,{std::numeric_limits<double>::quiet_NaN(),0.,0.})==Gate::Neither);
    assert(next(Q,Start).Remaining>1600.);
    assert(next(Q,Start).Aim.X==Start.X && next(Q,Q.Path[6]).Target==8);
    assert(next(Q,Q.Path[8]).Target==10 && next(Q,End).Remaining==0.);
    assert(next(Q,{End.X,End.Y+400.,End.Z}).Target==Q.Count-1);
    Q.Sign=-1;
    assert(next(Q,End).Remaining>1600.);
    assert(next(Q,Q.Path[9]).Target==8);
    assert(next(Q,Start).Remaining==0.);
}
}

int main(int argc,char** argv)
{
    const auto Track=EBMRailData::makeLine();
    assert(Track.ready);
    if(argc==2 && std::string_view(argv[1])=="--loop-readings")
    {
        readings(Track);
        return 0;
    }
    if(argc!=1)return 2;
    testPurse(Track,Gate::Hire);
    testPurse(Track,Gate::Outside);
    testContinuity(Track);
    testGates();
    testTap();
    testLanding();
    const EBMRailTickets::HomeTicket Ticket{true,-1};
    for(int cash=-4;cash<=16;++cash)
        for(int dest=-1;dest<=6;++dest)
            assert((R48Transfer::Session::validBalance(cash) &&
                    Ticket.offer(dest==0 ? 5:0,dest,cash)==EBMRailTickets::Offer::Buy)==
                (cash>=2 && cash<=12 && !(cash%2) && dest>=0 && dest<=5 && (!dest || cash>=4)));
    std::puts("Transfer passed 16,033 cross-level timetable comparisons, 2 entrances, 6 real fare returns, 168 cash choices, bent route, gate height and cold-load support clock.");
}
