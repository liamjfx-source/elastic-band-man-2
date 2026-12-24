#pragma once
// Read-only previews of the existing single train. Use an inexpensive copy
// for each inquiry. No payment, teleport, live clock change or seat reservation.
#include "RailBoards.h"

namespace EBMRailTickets
{
using namespace EBMAlpine;

struct Times
{
    double board=-1.;   // from now until a matching door opens
    double closes=-1.;  // from now until that door starts closing
    double ride=-1.;    // from start of closing to fully open at destination
    bool available() const {return board>=0. && closes>=board && ride>0.;}
};

inline Times quote(const Service& active,const Line& line,int from,int to)
{
    if(!active.ready() || !line.ready || active.riding() || from<0 || to<0 ||
       from>=NumStations || to>=NumStations || from==to)return {};
    auto copy=active;
    double elapsed=0.;
    // One entire out-and-back covers every platform and direction, even
    // immediately after the desired doors shut at a terminal.
    for(int i=0;i<=8*NumStations;++i)
    {
        if(copy.held())return {};
        if(copy.serves(from,to))
        {
            const double dwell=copy.remaining();
            int simulated=Service::Ticket;
            if(copy.board(from,to,simulated,true,true)!=Result::Accepted)return {};
            const double left=EBMRailBoards::untilDestination(copy,line);
            // A last-second boarding extends dwell to three seconds. The
            // current door countdown stays honest, and that extension is
            // excluded from the quoted running time after closing.
            if(left<=copy.remaining())return {};
            return {elapsed,elapsed+dwell,left-copy.remaining()};
        }
        const double step=std::max(copy.remaining(),.00000001);
        copy.advance(step);
        elapsed+=step;
    }
    return {};
}

struct Cell
{
    double left,top,width,height;
    bool contains(double x,double y) const
    {
        return x>left && x<left+width && y>top && y<top+height;
    }
};

inline Cell stationCell(int stop,double width,bool compact)
{
    // The six stops sit above the existing button area. Two rows keep
    // full station names legible on portrait windows.
    const int columns=compact?3:NumStations;
    const double gap=5.;
    const double w=(width-32.-gap*(columns-1))/columns;
    return {16.+(stop%columns)*(w+gap),compact?-99.+(stop/columns)*49.:-55.,w,44.};
}

struct Press
{
    unsigned action=0;
    int platform=-1,selected=-1;
    bool riding=false;
    std::uint64_t arrivals=0;
    bool matches(unsigned released,int currentPlatform,int destination,const Service& now) const
    {
        // A click started on one itinerary cannot book a different one.
        return action==released && currentPlatform==platform && selected==destination &&
            riding==now.riding() && arrivals==now.arrivals();
    }
};
} // namespace EBMRailTickets
