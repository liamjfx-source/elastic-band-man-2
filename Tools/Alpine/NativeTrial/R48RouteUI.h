#pragma once
#include "R48Chart.h"
#include "RailPlatforms.h"
#include "RailTickets.h"
#include <string>

// Shared by the game HUD and the offline layout tests. Units are virtual
// pixels. North is up. Train, terrain and hit targets share one transform.
namespace R48RouteUI
{
using namespace EBMAlpine;
using R48Chart::Point;
using Ink=std::uint32_t;
using Area=EBMRailTickets::Cell;
using Text=std::string;
constexpr int Close=NumStations;
constexpr Ink Navy=0x0b202bu,Paper=0xf6f6ecu,Dim=0xaac1c5u,Panel=0x14323fu;
constexpr Ink Amber=0xffc353u,Mint=0x70e8c7u,Orange=0xfb5b29u,Deep=0x061922u;
constexpr double AreaSide=620.;

struct Layout
{
    bool tall;
    double width,height,k,left,top;
    explicit Layout(double w,double h)
    {
        tall=w<h*1.035;
        width=tall ? 660.:1070.;
        height=tall ? 1095.:735.;
        k=std::min(w/(width+24.),h/(height+24.));
        left=(w-width*k)*.5;
        top=(h-height*k)*.5;
    }
    Area map() const {return {20.,72.,AreaSide,AreaSide};}
    Area close() const {return {width-150.,14.,130.,41.};}
    Area row(int s) const
    {
        if(tall)return {20.+(s%2)*315.,756.+(s/2)*76.,305.,70.};
        return {661.,133.+s*76.,389.,70.};
    }
    Point pin(Position p) const
    {
        const auto box=map();
        const auto at=R48Chart::pixel(p);
        return {box.left+at.x*AreaSide/R48Chart::Pixels,box.top+at.y*AreaSide/R48Chart::Pixels};
    }
    Area name(const Line& track,int s) const
    {
        const auto p=pin(track.at(track.stop[s]));
        constexpr double widths[]={162.,143.,132.,132.,159.,147.};
        constexpr double dx[]={23.,21.,45.,-155.,-184.,-91.};
        constexpr double dy[]={-33.,-13.,-32.,-18.,6.,-83.};
        return {p.x+dx[s],p.y+dy[s],widths[s],32.};
    }
    Area marker(const Line& track,int s) const
    {
        const auto p=pin(track.at(track.stop[s]));
        return {p.x-17.,p.y-17.,34.,34.};
    }
};

inline Text two(int n){return (n<10?"0":"")+std::to_string(n);}
inline Text time(double seconds)
{
    if(!std::isfinite(seconds) || seconds<0. || seconds>10000.)return "--";
    const int n=static_cast<int>(std::ceil(seconds-1.e-7));
    return two(n/60)+":"+two(n%60);
}
inline Text altitude(Position p)
{
    return std::to_string(static_cast<int>(std::lround(2800.+p.z*.01)))+" m";
}
inline Text length(double cm)
{
    const int n=static_cast<int>(std::lround(cm/10000.));
    return std::to_string(n/10)+"."+std::to_string(n%10)+" km";
}

struct Visit
{
    int platform,selected,cash;
    bool hazard;
    EBMRailTickets::HomeTicket ticket;
    bool canChoose(const Service& train) const
    {
        return !train.riding() && platform>=0 && platform<NumStations;
    }
};

inline Text detail(const Service& train,const Line& track,const Visit& v,int s)
{
    if(s<0 || s>=NumStations || !track.ready || !train.ready())return "";
    if(v.canChoose(train))
    {
        if(s==v.platform)return "You are here";
        using Offer=EBMRailTickets::Offer;
        switch(v.ticket.offer(v.platform,s,v.cash))
        {
            case Offer::Continue:return "Return paid";
            case Offer::Reserved:return "Return only";
            case Offer::ReturnToStop:return "Ticket held";
            case Offer::Empty:return "No fare";
            default:break;
        }
        if(v.hazard)return "On hold";
        const auto quote=EBMRailTickets::quote(train,track,v.platform,s);
        if(!quote.available())return "On hold";
        return "Ride "+time(quote.ride);
    }
    if(v.hazard)return "On hold";
    if(train.riding() && s==train.target())
    {
        if(train.requestedExit())return "Arrived";
        const double arrival=EBMRailBoards::untilDestination(train,track);
        return arrival<0.?"On hold":"In "+time(arrival);
    }
    const auto board=EBMRailPlatforms::departure(train,s,v.hazard);
    using State=EBMRailPlatforms::State;
    if(train.riding())
    {
        if(s==train.station() && train.phase()!=Phase::Moving)return "At station";
        if((s-train.station())*train.way()<=0 || (s-train.target())*train.way()>0)
            return s==train.boardedAt() ? "Boarded here":"";
    }
    switch(board.state)
    {
        case State::Boarding:return "Open "+time(board.seconds);
        case State::Opening:return "Opening";
        case State::Closing:return "Closing";
        case State::Held:return "On hold";
        case State::Due:return "In "+time(board.seconds);
        default:return "";
    }
}
inline Text status(const Service& train,const Line& track,const Visit& v)
{
    if(v.hazard)return "Stand clear of the track";
    if(train.riding())
    {
        if(train.requestedExit())return "Your stop   /   "+Text(Names[train.station()]);
        if(train.held())return "Waiting for a clear doorway";
        return "Riding to "+Text(Names[train.target()])+"   /   "+
            time(EBMRailBoards::untilDestination(train,track));
    }
    if(v.canChoose(train) && v.selected>=0 && v.selected<NumStations && v.selected!=v.platform)
    {
        const auto sale=v.ticket.offer(v.platform,v.selected,v.cash);
        using Offer=EBMRailTickets::Offer;
        if(sale==Offer::Empty)return "Insufficient fare";
        if(sale==Offer::Reserved)return "Last ticket reserved for Zermatt";
        if(sale==Offer::ReturnToStop)return "Rejoin at the ticketed platform";
        const auto q=EBMRailTickets::quote(train,track,v.platform,v.selected);
        if(!q.available())return "Waiting for a clear doorway";
        const auto payment=sale==Offer::Continue?"Paid return":"GBP 2";
        if(q.board>0.)return "Board in "+time(q.board)+"   /   "+payment;
        return "Doors close in "+time(q.closes)+"   /   "+payment;
    }
    return "Walk to a marked platform door";
}

template<class Painter>
inline void paint(Painter& out,const Layout& ui,const Line& track,const Service& train,const Visit& visit)
{
    if(!track.ready || !train.ready() || ui.k<=0.)return;
    const bool choose=visit.canChoose(train);
    const int selected=train.riding()?train.target():choose?visit.selected:-1;
    const Area chart=ui.map();
    const double seriesX=ui.tall?20.:661.;
    const double seriesY=ui.tall?707.:80.;
    const double seriesW=ui.tall?620.:389.;
    out.rect({0.,0.,ui.width,ui.height},Navy);
    out.rect({20.,16.,80.,39.},Orange);
    out.label({34.,20.,57.,30.},"R48",Paper);
    out.label({116.,17.,330.,35.},"Gornergrat Bahn",Paper);
    if(!ui.tall)out.label({456.,25.,350.,19.},"ZERMATT     /     SWITZERLAND",Dim);
    out.rect(ui.close(),Panel);
    out.label({ui.width-132.,23.,99.,21.},"M    Close",Mint);
    out.hit(Close,ui.close());
    out.image(chart);

    // Distance bar, north arrow and inset legend.
    const double bar=AreaSide*50000./R48Chart::Span;
    out.rect({34.,631.,133.,46.},Deep);
    out.label({46.,636.,106.,17.},"500 m",Paper);
    out.rect({46.,662.,bar,4.},Paper);
    out.rect({46.+bar*.5,662.,bar*.5,4.},Amber);
    out.rect({46.,658.,2.,8.},Paper);
    out.rect({46.+bar-2.,658.,2.,8.},Paper);
    out.rect({546.,631.,79.,46.},Deep);
    out.label({559.,644.,21.,20.},"N",Paper);
    out.line({596.,640.},{596.,666.},3.,Mint);
    out.line({596.,640.},{587.,653.},3.,Mint);
    out.line({596.,640.},{605.,653.},3.,Mint);

    for(int s=0;s<NumStations;++s)
    {
        const bool active=selected==s;
        const bool here=choose && s==visit.platform;
        const Ink fill=active?Amber:here?Mint:Navy;
        const Ink type=active || here?Deep:Paper;
        const Point p=ui.pin(track.at(track.stop[s]));
        const auto plate=ui.name(track,s);
        const Point tip{std::clamp(p.x,plate.left+3.,plate.left+plate.width-3.),
                        std::clamp(p.y,plate.top+3.,plate.top+plate.height-3.)};
        out.line(p,tip,2.5,Navy);
        out.rect(plate,fill);
        out.label({plate.left+9.,plate.top+5.,plate.width-17.,22.},Names[s],type);
        out.disk(p,12.,Navy);
        out.disk(p,8.5,here?Mint:active?Amber:Paper);
        out.disk(p,3.5,Navy);
        if(choose && !here)
        {
            out.hit(s,ui.marker(track,s));
            out.hit(s,plate);
        }
    }
    const Point live=ui.pin(track.at(train.distance()));
    out.disk(live,12.,Deep);
    out.disk(live,9.,Mint);
    out.disk(live,4.5,Deep);
    out.label({seriesX,seriesY,seriesW,21.},choose?"CHOOSE A DESTINATION":
              train.riding()?"YOUR JOURNEY":"NEXT SERVICE",Mint);
    out.label({seriesX,seriesY+24.,seriesW,18.},status(train,track,visit),Paper);
    for(int s=0;s<NumStations;++s)
    {
        const auto tile=ui.row(s);
        const bool active=s==selected,here=choose && s==visit.platform;
        const Ink fill=active?Amber:Panel;
        const Ink title=active?Deep:here?Mint:Paper;
        const Ink small=active?Navy:Dim;
        out.rect(tile,fill);
        const double x=tile.left,y=tile.top;
        if(here)out.rect({x,y,5.,tile.height},Mint);
        out.label({x+13.,y+12.,31.,19.},two(s+1),small);
        out.label({x+52.,y+9.,tile.width-65.,25.},Names[s],title);
        out.label({x+52.,y+40.,84.,18.},altitude(track.at(track.stop[s])),small);
        out.label({x+143.,y+40.,tile.width-154.,18.},detail(train,track,visit,s),title);
        if(choose && !here)out.hit(s,tile);
    }
    const double baseY=ui.tall?993.:605.;
    out.rect({seriesX,baseY,seriesW,2.},Panel);
    out.disk({seriesX+7.,baseY+23.},6.,Mint);
    out.label({seriesX+22.,baseY+13.,seriesW-22.,20.},
        "Train   /   "+length(train.distance()-track.stop.front())+" from Zermatt",Paper);
    out.label({seriesX,baseY+42.,seriesW,18.},choose?"Close the map to wait or board":
              train.riding()?"The train keeps moving with this map open":"Select a station at the platform",Dim);
    if(!ui.tall)out.label({seriesX,baseY+73.,seriesW,16.},"Dashed line    /    Tunnel",Dim);
    const Text credits="\xc2\xa9 OpenStreetMap contributors     /     swisstopo     /     Copernicus DEM";
    out.label({20.,ui.height-32.,610.,16.},credits,Dim);
}
}
