#pragma once
// Read-only previews of the existing single train. Use an inexpensive copy
// for each inquiry. No payment, teleport, live clock change or seat reservation.
#include "RailBoards.h"

namespace EBMRailTickets
{
using namespace EBMAlpine;

// The disposable Entry trial has no income sources. Keep the final fare
// for Zermatt. A rider who breaks that last trip keeps the paid remainder
// at the same station. No balance or credit is shared with the main game.
enum class Offer { Buy, Reserved, Continue, Empty, ReturnToStop };
struct HomeTicket
{
    bool enabled=false;
    int pausedAt=-1;

    constexpr bool finalFare(int cash) const
    {
        return enabled && cash>=0 && cash<2*Service::Ticket;
    }
    constexpr Offer offer(int from,int to,int cash) const
    {
        if(from<0 || from>=NumStations || to<0 || to>=NumStations || from==to || cash<0)
            return Offer::Empty;
        if(enabled && pausedAt>0)
        {
            if(pausedAt!=from)return Offer::ReturnToStop;
            return to==0 ? Offer::Continue : Offer::Reserved;
        }
        if(cash<Service::Ticket)return Offer::Empty;
        return finalFare(cash) && to!=0 ? Offer::Reserved : Offer::Buy;
    }
    Result board(Service& train,int from,int to,int& cash,bool onPlatform,bool safe) const
    {
        if(!enabled)return train.board(from,to,cash,onPlatform,safe);
        const auto choice=offer(from,to,cash);
        if(choice==Offer::Buy)return train.board(from,to,cash,onPlatform,safe);
        if(choice!=Offer::Continue)return Result::InsufficientFunds;
        // Follow the normal door, direction and safety checks. The already
        // paid fare is applied once to this leg, without touching cash.
        int credit=Service::Ticket;
        return train.board(from,to,credit,onPlatform,safe);
    }
    Result leave(Service& train,int& cash,bool clear)
    {
        if(!enabled)return train.exit(cash,clear);
        const int destination=train.target(),start=train.boardedAt(),here=train.station();
        int surrendered=0;
        const auto result=train.exit(pausedAt>0 ? surrendered : cash,clear);
        if(result!=Result::Accepted)return result;
        if(here!=start)
        {
            pausedAt=(destination==0 && here>0 && here<start && cash<Service::Ticket) ? here : -1;
        }
        // Cancelling a continuation keeps its original stop and never
        // converts a spent fare into cash. First boarding refunds as usual.
        return result;
    }
    int prefer(int platform,int usual,int cash) const
    {
        return platform>0 && finalFare(cash) ? 0 : usual;
    }
};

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

// The optional walking panel occupies the upper left. All controls stay
// above the centre of the view, including the High Ridge connection.
struct WalkPanel
{
    static constexpr double Width=456.,Margin=14.,Height=114.,WithTransfer=157.;
    static constexpr Cell Full{12.,69.,71.,35.},Map{88.,69.,71.,35.};
    static constexpr Cell Prev{164.,69.,37.,35.},Next{206.,69.,37.,35.};
    static constexpr Cell Wait{248.,69.,80.,35.},Board{333.,69.,111.,35.};
    static constexpr Cell Home{164.,69.,280.,35.},Transfer{12.,112.,432.,35.};
    static double scale(double w,double h)
    {
        return std::min(1.25,std::min(w/(Width+Margin*2.),h/480.));
    }
};

// Transfer and map share the right face button. Act on exactly one
// press. An open map always owns the button, even beside an entrance.
enum class MenuAction { None, Open, Close, Transfer };
constexpr MenuAction menuAction(bool isOpen,bool atGate,bool canMap,
                                bool mapKey,bool rightFace,bool transferKey)
{
    if(isOpen)return mapKey || rightFace ? MenuAction::Close:MenuAction::None;
    if(mapKey)return canMap?MenuAction::Open:MenuAction::None;
    if(atGate && (rightFace || transferKey))return MenuAction::Transfer;
    if(rightFace && canMap)return MenuAction::Open;
    return MenuAction::None;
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
