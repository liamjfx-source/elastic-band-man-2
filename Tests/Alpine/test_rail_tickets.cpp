#include "RailData.h"
#include "RailTickets.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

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

void homeTickets()
{
    const auto line=EBMRailData::makeLine();
    HomeTicket ordinary;
    for(int funds=0;funds<=64;++funds)
    for(int from=0;from<NumStations;++from)
    for(int to=0;to<NumStations;++to)
    {
        if(from==to)continue;
        HomeTicket ticket{true,-1};
        const bool paid=funds>=Service::Ticket;
        const bool can=paid && (to==0 || funds>=2*Service::Ticket);
        test(ticket.offer(from,to,funds)==(can?Offer::Buy:paid?Offer::Reserved:Offer::Empty),
             "final fare display");
        test(ordinary.offer(from,to,funds)==(paid?Offer::Buy:Offer::Empty),"live wallet not reserved");
        test(ticket.prefer(from,to,funds)==((from>0 && funds<4)?0:to),"default return");
        Service train;
        test(train.start(line) && train.waitFor(from,to,true)==Result::Accepted,"find outgoing");
        int cash=funds;
        auto before=train;
        test((ticket.board(train,from,to,cash,true,true)==Result::Accepted)==can,"display agrees with gate");
        test(train.riding()==can && cash==funds-(can?2:0),"only valid fare charged");
        if(can)
        {
            test(ticket.leave(train,cash,true)==Result::Accepted && cash==funds &&
                 ticket.pausedAt==-1,"ordinary pre-departure cancellation");
        }
        int live=funds;
        test((ordinary.board(before,from,to,live,true,true)==Result::Accepted)==paid,"normal funds apply");
    }
    // Every subset of the possible breaks between the boarding point
    // and Zermatt. Repeated cancellation cannot cash a used ticket.
    int itineraries=0;
    for(int first=1;first<NumStations;++first)
    for(int mask=0;mask<(1<<(first-1));++mask)
    {
        HomeTicket ticket{true,-1};
        Service train;
        int cash=2;
        test(train.start(line) && train.waitFor(first,0,true)==Result::Accepted,"last fare");
        test(ticket.board(train,first,0,cash,true,true)==Result::Accepted && cash==0,"paid once");
        for(int stop=first-1;stop>=0;--stop)
        {
            train.advance(train.remaining()+Schedule::DoorTime+2.);
            test(!train.doorsOpen() && ticket.leave(train,cash,true)==Result::DoorsShut,"motion locked");
            train.advance(train.secondsToNextOpen()+.001);
            test(train.station()==stop && train.doorsOpen(),"intermediate arrival");
            if(stop>0 && !(mask & (1<<(stop-1))))continue;
            const int saved=ticket.pausedAt;
            test(ticket.leave(train,cash,false)==Result::Unsafe && train.riding() &&
                 ticket.pausedAt==saved && cash==0,"obstructed exit keeps ticket");
            test(ticket.leave(train,cash,true)==Result::Accepted && !train.riding() && cash==0,
                 "clear exit no refund mid-journey");
            if(!stop)break;
            test(ticket.pausedAt==stop && ticket.offer(stop,0,0)==Offer::Continue,"continuation saved");
            test(ticket.offer(stop+1,0,0)==Offer::ReturnToStop,"no station hopping");
            test(ticket.board(train,stop+1,0,cash,true,true)!=Result::Accepted,"wrong platform rejected");
            test(ticket.board(train,stop,stop+1,cash,true,true)!=Result::Accepted,"no free uphill");
            test(ticket.board(train,stop,0,cash,false,true)==Result::NoPlatform,"requires door zone");
            test(ticket.board(train,stop,0,cash,true,false)==Result::Unsafe,"combat blocks resumption");
            train.advance(39.);
            test(ticket.board(train,stop,0,cash,true,true)==Result::DoorsShut,"cannot catch moving train");
            test(train.waitFor(stop,0,true)==Result::Accepted,"next downhill service");
            for(int repeat=0;repeat<3;++repeat)
            {
                test(ticket.board(train,stop,0,cash,true,true)==Result::Accepted && cash==0,"reboard paid leg");
                test(ticket.leave(train,cash,true)==Result::Accepted && cash==0 &&
                     ticket.pausedAt==stop,"no refund farming");
            }
            test(ticket.board(train,stop,0,cash,true,true)==Result::Accepted && cash==0,
                 "continued after three cancellations");
        }
        test(ticket.pausedAt==-1 && !train.riding() && train.station()==0 && cash==0,
             "ticket surrendered at Zermatt");
        test(ticket.board(train,0,5,cash,true,true)==Result::InsufficientFunds,"spent once");
        ++itineraries;
    }
    test(itineraries==31,"all final return itineraries");
}

void touch()
{
    const auto line=EBMRailData::makeLine();
    Service train;
    test(train.start(line),"service");
    for(bool open:{false,true})for(bool gate:{false,true})for(bool enabled:{false,true})
    for(bool m:{false,true})for(bool b:{false,true})for(bool t:{false,true})
    {
        using Action=MenuAction;
        const auto action=menuAction(open,gate,enabled,m,b,t);
        test((action==Action::Transfer)==(!open && gate && !m && (b || t)),"only a closed gate can transfer");
        test((action==Action::Open)==(!open && enabled && (m || (!gate && b))),"off-gate map");
        test((action==Action::Close)==(open && (b || m)),"map dismissal wins");
        if(open && t && !b && !m)test(action==Action::None,"no hidden transfer");
    }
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
        using P=WalkPanel;
        const double k=P::scale(width,height);
        for(bool transfer:{false,true})for(bool boarding:{true,false})
        {
            const double top=P::Margin*k;
            const double total=transfer?P::WithTransfer:P::Height;
            test(k>0. && top>0. && top+k*P::Width<width && top+k*total<height*.5,
                 "small panel leaves view centre and feet clear");
            std::vector<Cell> actions{P::Full,P::Map};
            if(boarding)actions.insert(actions.end(),{P::Prev,P::Next,P::Wait,P::Board});
            else actions.push_back(P::Home);
            if(transfer)actions.push_back(P::Transfer);
            for(const auto& box:actions)
            {
                test(box.left>0. && box.left+box.width<P::Width && box.top>=69. && box.top+box.height<total &&
                     box.height==35. && box.width>=37.,"small controls inside strip");
                const double x=(top+k*(box.left+box.width*.5)-top)/k;
                const double y=(top+k*(box.top+box.height*.5)-top)/k;
                for(const auto& other:actions)
                {
                    test(other.contains(x,y)==(&box==&other),"one target at button centre");
                    if(&box!=&other)test(box.left+box.width<=other.left || other.left+other.width<=box.left ||
                        box.top+box.height<=other.top || other.top+other.height<=box.top,
                        "no overlapping panel actions");
                }
            }
        }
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
    homeTickets();
    std::printf("PASS %d ticket and platform checks, 30 pairs, four phases, 77 viewport sizes, 308 small panels, 64 map and transfer combinations, 31 broken returns\n",checks);
}
