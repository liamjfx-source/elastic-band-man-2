#include "R48LinkState.h"
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace R48Transfer;

void testPurse(const EBMAlpine::Line& Line,Gate GateName)
{
    Session Travel;
    int Balance=12;
    const EBMRailTickets::HomeTicket Ticket{true,-1};
    assert(!Travel.arrive(Balance) && !Travel.transfer(GateName,true));
    assert(!Travel.land(Gate::Outside,true) && !Travel.land(Gate::Hire,false));
    assert(Travel.land(Gate::Hire,true));
    for(int turn=1;turn<=3;++turn)
    {
        assert(!Travel.transfer(Gate::Neither,true));
        assert(!Travel.transfer(GateName,false));
        assert(Travel.transfer(GateName,true));
        assert(!Travel.transfer(GateName,true) && !Travel.land(GateName,true));
        assert(Travel.arrive(Balance));
        assert(Balance==12-4*(turn-1));
        assert(!Travel.arrive(Balance) && !Travel.transfer(GateName,true));
        EBMAlpine::Service Train;
        assert(Train.start(Line));
        using Decision=EBMAlpine::Result;
        for(int stop:{5,0})
        {
            const int from=5-stop;
            assert(Ticket.offer(from,stop,Balance)==EBMRailTickets::Offer::Buy);
            assert(Ticket.board(Train,from,stop,Balance,true,true)==Decision::Accepted);
            assert(!Travel.back(from,true,true,Balance));
            assert(Train.skip()==Decision::Accepted && Train.station()==stop);
            assert(!Travel.back(stop,true,false,Balance));
            assert(Train.exit(Balance,true)==Decision::Accepted);
            if(stop==5)assert(!Travel.back(stop,false,true,Balance));
        }
        assert(!Travel.back(0,false,false,Balance) && !Travel.back(0,false,true,Travel.Wallet+2));
        assert(Travel.back(0,false,true,Balance));
        assert(!Travel.back(0,false,true,Balance));
        assert(!Travel.land(GateName==Gate::Outside?Gate::Hire:Gate::Outside,true));
        assert(Travel.land(GateName,true) && Travel.Wallet==12-turn*4 && Travel.Returns==turn);
    }
    assert(Travel.transfer(GateName,true));
    Balance=12;
    assert(Travel.arrive(Balance) && Balance==0);
    assert(Ticket.offer(5,0,Balance)==EBMRailTickets::Offer::Empty && Travel.back(0,false,true,0));
    assert(Travel.land(GateName,true));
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

int main()
{
    const auto Track=EBMRailData::makeLine();
    assert(Track.ready);
    testPurse(Track,Gate::Hire);
    testPurse(Track,Gate::Outside);
    testGates();
    const EBMRailTickets::HomeTicket Ticket{true,-1};
    for(int cash=-4;cash<=16;++cash)
        for(int dest=-1;dest<=6;++dest)
            assert((R48Transfer::Session::validBalance(cash) &&
                    Ticket.offer(dest==0 ? 5:0,dest,cash)==EBMRailTickets::Offer::Buy)==
                (cash>=2 && cash<=12 && !(cash%2) && dest>=0 && dest<=5 && (!dest || cash>=4)));
    std::puts("Transfer passed 2 entrances, 6 real fare returns, 168 cash choices, bent route and gate height.");
}
