#include "RailData.h"
#include "RailTickets.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace EBMRailTickets;
int checks=0;
void test(bool ok,const char* where)
{
    ++checks;
    if(!ok){std::fprintf(stderr,"ticket check failed: %s\n",where);std::exit(1);}
}

void destinations()
{
    const auto line=EBMRailData::makeLine();
    Service current;
    test(!quote(current,line,0,5).available(),"no service");
    test(current.start(line),"dispatch");
    test(!quote(current,line,-1,3).available(),"missing platform");
    test(!quote(current,line,2,6).available(),"nonexistent stop");
    test(!quote(current,line,4,4).available(),"same stop");
    current.threshold(true);
    test(!quote(current,line,0,5).available() && !quote(current,line,2,1).available(),"door blocked");
    current.threshold(false);
    current.advance(23.995);
    auto atDoor=quote(current,line,0,5);
    test(std::abs(atDoor.closes-.005)<1.e-7,"last instant");
    test(std::abs(atDoor.ride-1980.)<1.e-7,"late entry excludes extra dwell");
    current.advance(.006);
    test(quote(current,line,0,5).board>3900.,"missed departure");
    current.threshold(true);
    test(!quote(current,line,0,5).available(),"reopening");
    current.threshold(false);
    current.advance(1.);
    test(quote(current,line,0,5).board==0.,"door released");

    bool seen[4]={};
    for(int i=0;i<762;++i)
    {
        const auto phase=current.phase();
        seen[static_cast<int>(phase)]=true;
        const auto distance=current.distance();
        const auto calls=current.arrivals();
        for(int a=0;a<NumStations;++a)
        for(int b=0;b<NumStations;++b)
        {
            if(a==b)continue;
            const auto times=quote(current,line,a,b);
            test(times.available() && times.closes<=4070. && times.ride<=1980.0001,"bounded forecast");
            test((times.board==0.)==current.serves(a,b),"direction");
            Service journey=current;
            if(times.board>.01)
            {
                journey.advance(times.board-.01);
                test(!journey.serves(a,b),"not open yet");
                journey.advance(.010001);
            }
            else journey.advance(times.board+.000001);
            test(journey.serves(a,b),"matching train at projected time");
            test(std::abs(times.closes-times.board-journey.remaining())<.00001,"close time");
            int wallet=5;
            test(journey.board(a,b,wallet,true,true)==Result::Accepted && wallet==3,"real ticket");
            test(!quote(journey,line,a,b).available(),"already on board");
            journey.advance(journey.remaining()+times.ride-.01);
            test(journey.station()==b && !journey.doorsOpen(),"doors still moving");
            journey.advance(.011);
            test(journey.requestedExit() && journey.station()==b,"arrived at quoted time");
            test(journey.exit(wallet,true)==Result::Accepted && wallet==3,"paid once");
            test(current.phase()==phase && current.distance()==distance &&
                current.arrivals()==calls && !current.riding(),"preview never moves train");
        }
        current.advance(5.41);
    }
    for(bool visited:seen)test(visited,"cover each phase");
}

void touch()
{
    const auto line=EBMRailData::makeLine();
    Service train;
    test(train.start(line),"service");
    const Press key{8,0,2,false,0};
    test(key.matches(8,0,2,train),"stable selection");
    test(!key.matches(9,0,2,train),"different tile");
    test(!key.matches(8,0,4,train),"changed itinerary");
    test(!key.matches(8,1,2,train),"changed platform");
    int coins=12;
    train.board(0,2,coins,true,true);
    test(!key.matches(8,0,2,train),"boarding changed");
    train.skip();
    train.exit(coins,true);
    test(!key.matches(8,0,2,train),"arrival changed");
    for(const auto width:{320.,360.,412.,640.,719.,720.,950.,1024.,1440.,1920.,3840.})
    for(const auto height:{240.,320.,540.,720.,900.,1080.,2160.})
    {
        const bool narrow=width<720.;
        const double ui=std::clamp(std::min(width/(narrow?385.:950.),height/545.),.54,1.65);
        const double w=std::min(narrow?366.:735.,width/ui-16.);
        const double left=(width-w*ui)*.5,bottom=height-(narrow?224.:178.)*ui;
        for(int i=0;i<NumStations;++i)
        {
            auto a=stationCell(i,w,narrow);
            test(left+ui*a.left>0. && left+ui*(a.left+a.width)<width &&
                bottom+ui*a.top>0. && a.top+a.height<0.,"fully on screen");
            test(a.width>=104. && a.height>=44.,"legible layout");
            test(a.contains(a.left+a.width*.5,a.top+a.height*.5),"tile centre");
            for(int j=0;j<i;++j)
            {
                auto b=stationCell(j,w,narrow);
                test(a.left>=b.left+b.width || a.top>=b.top+b.height,"separate touch targets");
            }
        }
    }
}
}

int main()
{
    destinations();
    touch();
    std::printf("PASS %d ticket and platform checks, 30 pairs, four phases, 77 viewport sizes\n",checks);
}
