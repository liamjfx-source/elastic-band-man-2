#include "RailProtection.h"
#include "RailData.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace EBMRailProtection;
long tests=0;
void check(bool passed,const char* message)
{
    ++tests;
    if (!passed) {std::fprintf(stderr,"protection: %s\n",message);std::exit(1);}
}
Walker pedestrian(const Line& line,double d,double side)
{
    return {line.centre(d).platform(0.,side,95.),46.,96.};
}
void obstruct(const Line& line,int stop,int dir,double at,double dt,Pace pace=Pace::Timetable)
{
    Service train;
    Signal signal;
    const int to=stop+dir;
    check(train.start(line,pace) && train.waitFor(stop,to,true)==Result::Accepted,"start");
    const auto initial=train.arrivals();
    const double span=std::abs(line.stop[to]-line.stop[stop]);
    const double length=line.stop.back()-line.stop.front();
    const auto leg=Schedule::leg(span,length,dir);
    const double station=line.stop[stop];
    // Approach at cruise, with the pedestrian about 45 m further up the line.
    const double start=std::max(0.,at-4500.);
    const double offset=station+at*dir;
    const auto walker=pedestrian(line,offset,0.);
    train.advance(train.remaining()+Schedule::DoorTime+(start/leg.cruise+Schedule::Ramp*.5)/train.motionRate());
    bool braked=false;
    const int ticks=static_cast<int>(30./dt);
    for (int i=0;i<=ticks;++i)
    {
        train.threshold(false);
        signal.update(train,line,walker,dt);
        check(train.arrivals()==initial && !train.doorsOpen(),"false arrival or doors");
        check(!conflict(line,train.distance(),walker),"pedestrian clipping");
        check((offset-train.distance())*dir>1800.,"missed stop");
        if (signal.warning && signal.speed>1.) braked=true;
        if (signal.stopped) break;
    }
    if (!braked || !signal.stopped || !signal.warning)
        std::fprintf(stderr,"stop %d dir %d at %.1f dt %.5f flagged %d dist %.3f room %.3f vel %.3f\n",
            stop,dir,at,dt,braked,train.distance(),clearance(line,train,walker),signal.speed);
    check(braked && signal.stopped && signal.warning,"no controlled stop");
    const double stopped=train.distance();
    for (int i=0;i<8;++i)
    {
        train.threshold(false);
        signal.update(train,line,walker,1.);
        if (!signal.stopped || train.distance()!=stopped || train.door()!=0.)
            std::fprintf(stderr,"hold fail from %d to %d dt %.6f rate %.1f step %d before %.9f after %.9f room %.4f stopped %d speed %.8f\n",
                         stop,to,dt,train.motionRate(),i,stopped,train.distance(),clearance(line,train,walker),signal.stopped,signal.speed);
        check(signal.stopped && train.distance()==stopped && train.door()==0.,"failed hold");
    }
    // After the pedestrian steps off the rails, reaccelerate, keeping the
    // same service, direction and remaining time to the next open doors.
    const auto clear=pedestrian(line,offset,800.);
    for (int i=0;i<180;++i)
    {
        train.threshold(false);
        signal.update(train,line,clear,.05/train.motionRate());
        if (i==0) check(signal.speed>0. && signal.speed<5.,"jerk on release");
    }
    check(!signal.stopped && !signal.warning && train.way()==dir &&
          (train.distance()-stopped)*dir>1600.,"failed restart");
    train.advance(train.secondsToNextOpen()+.0001);
    check(train.doorsOpen() && train.station()==to && train.arrivals()==initial+1,"missed station");
}
}

int main()
{
    const auto line=EBMRailData::makeLine();
    check(line.ready,"line");
    for (int stop=0;stop<NumStations;++stop)
    for (int dir:{1,-1})
    {
        const int to=stop+dir;
        if (to<0 || to>=NumStations) continue;
        Service train;
        Signal signal;
        check(train.start(line) && train.waitFor(stop,to,true)==Result::Accepted,"setup");
        for (double along:{485.,-485.})
        for (double side:{225.,310.,360.,425.,490.})
        {
            const Walker safe{line.station(stop).platform(along,side,155.),46.,96.};
            check(clearance(line,train,safe)==Free,"false stop at platform");
        }
        auto end=pedestrian(line,train.distance()+1850.*dir,0.);
        signal.update(train,line,end,.2);
        check(train.held() && signal.stopped && train.doorsOpen(),"station obstruction");
        train.threshold(false);
        int cash=12;
        check(train.board(stop,to,cash,true,true)==Result::Accepted,"safe board");
        signal.update(train,line,{},train.secondsToNextOpen()+.01);
        check(train.requestedExit() && !signal.warning && cash==10,"rider self-block");
        for (double dt:{1./120.,1./30.,.4})
            for (const auto pace:{Pace::Timetable,Pace::Preview5})
                obstruct(line,stop,dir,std::abs(line.stop[to]-line.stop[stop])*.57,dt,pace);
    }
    // Match the isolated Matrix test at the first departure, including
    // a small and a larger player capsule and a ten-second hold.
    for (double radius:{32.,46.,65.})
    {
        Service train;
        Signal signal;
        check(train.start(line),"platform start");
        const double start=train.distance();
        Walker pedestrianOnTrack{line.at(start+5000.)+Position{0.,0.,104.},radius,96.};
        for (int step=0;step<800 && !signal.stopped;++step)
        {
            train.threshold(false);
            signal.update(train,line,pedestrianOnTrack,.1);
        }
        const double stopped=train.distance();
        check(signal.stopped && stopped>start+1000. && stopped<start+3200. &&
              !conflict(line,stopped,pedestrianOnTrack) && train.door()==0.,"matrix protected stop");
        for (int step=0;step<10;++step) signal.update(train,line,pedestrianOnTrack,1.);
        check(train.distance()==stopped,"matrix protected hold");
        const Walker onDeck{line.station(0).platform(485.,360.,159.),radius,96.};
        for (int step=0;step<90;++step) signal.update(train,line,onDeck,.1);
        check(!signal.warning && train.distance()>stopped+1500.,"matrix restart");
    }
    for (double at=6000.;at<line.stop[1]-line.stop[0]-6000.;at+=4500.)
        obstruct(line,0,1,at,.1);
    std::printf("Approach protection passed %ld checks. Both paces, directions, grades, bends, platform margins, hold and release.\n",tests);
}
