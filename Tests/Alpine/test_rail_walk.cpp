#include "R48Pedestrian.h"

#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace R48Walk;

double height(double Y)
{
    const double Offset=59047.-Y;
    return 2096.59-.2876*(Offset<225.?Offset:225.);
}

Guide make()
{
    Guide Q;
    assert(!Q.add({4838.,59046.,2096.59}));
    assert(Q.add({4838.,59047.,2096.59}));
    assert(!Q.add({4838.,59047.,2096.59}));
    assert(!Q.add({4838.,59022.,2046.59}));
    assert(!Q.begin());
    Point P=Q.Path[0];
    for(int I=0;I<28;++I)
    {
        if(I==4 || I==5)P.X+=25.;
        else if(I==18 || I==19)P.X-=25.;
        else P.Y-=25.;
        P.Z=height(P.Y);
        assert(Q.add(P));
    }
    for(int I=0;I<33;++I)
    {
        if(I%3==2)P.X-=100.;
        else P.Y-=100.;
        assert(Q.add(P));
    }
    assert(Q.begin() && !Q.begin() && !Q.add(P));
    return Q;
}

void roundTrip(int Hz)
{
    Guide Q=make();
    Input Order{};
    State Player{Q.Path[0],0.,true};
    int Starts=0,Turns=0;
    for(int Frame=0;Frame<Hz*140;++Frame)
    {
        const double Dt=1./Hz;
        const auto Action=Q.advance(Player,Dt,Order);
        if(Action==Result::Done)
        {
            assert(Starts==1 && Turns==1 && Q.Finished && Q.PeakDrift<=18. && Q.PeakHeight<=18.);
            assert(Guide::flat(Player.Foot,Q.Path[0])<4. && Q.Covered>Q.Length*1.70);
            assert(Q.advance(Player,Dt,Order)==Result::Invalid);
            std::printf("Synthetic pedestrian %d Hz, %.2f cm, peak drift %.2f cm\n",
                        Hz,Q.Covered,Q.PeakDrift);
            return;
        }
        if(Action==Result::Start)++Starts;
        if(Action==Result::Return)++Turns;
        assert(Action==Result::Start || Action==Result::Pause || Action==Result::Settling ||
               Action==Result::Steer || Action==Result::Return);
        Player.Speed=420.*std::hypot(Order.X,Order.Y);
        assert(Player.Speed<180.);
        Player.Foot.X+=420.*Order.X*Dt;
        Player.Foot.Y+=420.*Order.Y*Dt;
        Player.Foot.Z=height(Player.Foot.Y);
    }
    assert(false);
}

Guide start()
{
    Guide Q=make();
    Input Cmd;
    State Player{Q.Path[0],0.,true};
    for(int I=0;I<4;++I)assert(Q.advance(Player,.01,Cmd)==Result::Settling);
    assert(Q.advance(Player,.01,Cmd)==Result::Start);
    return Q;
}

void failures()
{
    Input Cmd;
    State Player{{4838.,59047.,2096.59},0.,true};
    Guide Q=start();
    Player.Grounded=false;
    assert(Q.advance(Player,.01,Cmd)==Result::Unsupported);
    Player.Grounded=true;
    Player.Foot.X-=120.;
    assert(Q.advance(Player,.01,Cmd)==Result::Discontinuous);
    Player.Foot.X+=98.;
    assert(Q.advance(Player,.1,Cmd)==Result::Lost);
    Q=start();
    Player.Foot=Q.Path[0];
    for(int i=0;i<59;++i)assert(Q.advance(Player,.1,Cmd)==Result::Steer);
    assert(Q.advance(Player,.2,Cmd)==Result::Stalled);
    Q=make();
    Player.Grounded=false;
    for(int i=0;i<8;++i)assert(Q.advance(Player,.5,Cmd)==Result::Settling);
    assert(Q.advance(Player,.1,Cmd)==Result::Unsupported);
    Player.Foot.X=std::numeric_limits<double>::quiet_NaN();
    assert(Q.advance(Player,.1,Cmd)==Result::Invalid);
}
}

int main()
{
    for(const int Hz:{10,15,20,24,30,48,60,72,90,120,165,240})roundTrip(Hz);
    failures();
}
