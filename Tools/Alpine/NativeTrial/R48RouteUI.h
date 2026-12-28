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

// The passenger route and the exploration map share no movement commands.
// The extra locator is only visible away from a boarding mark, on foot.
struct Pedestrian
{
    Position feet{};
    double yaw=0.;
    bool valid=false;
};
constexpr Ink Rose=0xff789bu;
inline Text compass(double yaw)
{
    constexpr const char* words[]={"E","SE","S","SW","W","NW","N","NE"};
    if(!std::isfinite(yaw))return "";
    const double unit=(std::remainder(yaw,360.)+360.+22.5)/45.;
    return words[static_cast<int>(unit)%8];
}

struct Locator
{
    int station=-1;
    double metres=0.;
    Point mark{},forward{},anchor{};
    bool outside=false,margin=false;
    EBMRailPlatforms::Approach nearby{};
    bool active() const {return station>=0;}
    bool covers(Area box) const
    {
        return active() && mark.x>box.left-23. && mark.x<box.left+box.width+23. &&
               mark.y>box.top-23. && mark.y<box.top+box.height+23.;
    }
    Text proximity() const
    {
        if(!active())return "";
        if(nearby.station>=0)
        {
            using Aim=EBMRailPlatforms::Aim;
            const Text where=nearby.aim==Aim::Ramp?"Ramp":nearby.aim==Aim::Platform?"Platform":
                nearby.side<0?"Door B":"Door A";
            return Text(Names[station])+"   /   "+where+"   "+std::to_string(
                static_cast<int>(std::ceil(nearby.metres-1.e-7)))+" m";
        }
        const Text howFar=metres<1000.?std::to_string(static_cast<int>(std::lround(metres)))+" m":
            length(100.*metres);
        return "Nearest   /   "+Text(Names[station])+"   "+howFar;
    }
};
inline Locator locate(const Layout& ui,const Line& line,const Pedestrian& walker)
{
    Locator result;
    const auto feet=walker.feet;
    if(!walker.valid || !line.ready || !feet.finite() || !std::isfinite(walker.yaw) ||
       std::abs(feet.x)>1008000. || std::abs(feet.y)>1008000. || std::abs(feet.z)>260000.)return result;
    // The arrow points where the player is looking on the map. Beyond the
    // crop, point out to the actual location and make the change explicit.
    const auto p=ui.pin(feet);
    const auto chart=ui.map();
    const Point middle={chart.left+chart.width*.5,chart.top+chart.height*.5};
    const auto dx=p.x-middle.x,dy=p.y-middle.y;
    result.outside=std::max(std::abs(dx),std::abs(dy))>AreaSide*.5;
    const double inset=AreaSide*.5-22.;
    const double factor=inset/std::max({inset,std::abs(dx),std::abs(dy)});
    result.mark={middle.x+dx*factor,middle.y+dy*factor};
    result.margin=factor<1.;
    const double edge=(AreaSide*.5-2.)/std::max({AreaSide*.5-2.,std::abs(dx),std::abs(dy)});
    result.anchor={middle.x+dx*edge,middle.y+dy*edge};
    const double angle=result.outside?std::atan2(dy,dx):walker.yaw/DegPerRad;
    result.forward={std::cos(angle),std::sin(angle)};
    result.nearby=EBMRailPlatforms::guideToDoor(line,feet);
    for(int s=0;s<NumStations;++s)
    {
        const auto delta=line.at(line.stop[s])-feet;
        const auto metres=std::hypot(delta.x,delta.y)*.01;
        if(!result.active() || metres<result.metres)
        {
            result.station=s;
            result.metres=metres;
        }
    }
    return result;
}

struct MapLabels
{
    Area scale{34.,631.,133.,46.},north{546.,631.,79.,46.};
    std::array<Area,NumStations> names{};
    MapLabels(const Layout& ui,const Line& line,const Locator& walk,Point train)
    {
        for(int s=0;s<NumStations;++s)names[s]=ui.name(line,s);
        if(!walk.active())return;
        if(walk.covers(scale))scale.top=85.;
        if(walk.covers(north))north.top=85.;
        // Off-platform labels have no hit targets. Reposition an obscured
        // name instead of hiding the visitor under a label. Preserve every
        // selectable rectangle unchanged when the ticket picker is active.
        for(int s=0;s<NumStations;++s)
        {
            if(!walk.covers(names[s]))continue;
            const auto clear=[&](Area a)
            {
                const auto map=ui.map();
                if(walk.covers(a) || a.top<map.top+4. || a.top+a.height>map.top+map.height-4. ||
                   a.left<map.left+4. || a.left+a.width>map.left+map.width-4.)return false;
                const auto touches=[&](Area b)
                {
                    return a.left<b.left+b.width+3. && a.left+a.width>b.left-3. &&
                           a.top<b.top+b.height+3. && a.top+a.height>b.top-3.;
                };
                if(touches(scale) || touches(north) || touches({train.x-12.,train.y-12.,24.,24.}))return false;
                for(int n=0;n<NumStations;++n)
                    if((n!=s && touches(names[n])) || touches(ui.marker(line,n)))return false;
                return true;
            };
            constexpr Point directions[]={{0.,1.},{0.,-1.},{1.,0.},{-1.,0.},
                                         {-1.,1.},{1.,1.},{-1.,-1.},{1.,-1.}};
            for(double shift=28.;shift<=196. && walk.covers(names[s]);shift+=14.)
            {
                for(const auto axis:directions)
                {
                    auto candidate=names[s];
                    candidate.left+=axis.x*shift;
                    candidate.top+=axis.y*shift;
                    if(clear(candidate)){names[s]=candidate;break;}
                }
            }
        }
    }
};

struct Visit
{
    int platform,selected,cash;
    bool hazard;
    EBMRailTickets::HomeTicket ticket;
    Pedestrian pedestrian{};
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
inline Locator paint(Painter& out,const Layout& ui,const Line& track,const Service& train,const Visit& visit)
{
    if(!track.ready || !train.ready() || ui.k<=0.)return {};
    const bool choose=visit.canChoose(train);
    const int selected=train.riding()?train.target():choose?visit.selected:-1;
    const Area chart=ui.map();
    const Point live=ui.pin(track.at(train.distance()));
    const Locator walk=!choose && !train.riding()?locate(ui,track,visit.pedestrian):Locator{};
    const MapLabels labels(ui,track,walk,live);
    const double seriesX=ui.tall?20.:661.;
    const double seriesY=ui.tall?707.:80.;
    const double seriesW=ui.tall?620.:389.;
    out.rect({0.,0.,ui.width,ui.height},Navy);
    out.rect({20.,16.,80.,39.},Orange);
    out.label({34.,20.,57.,30.},"R48",Paper);
    out.label({116.,17.,330.,35.},train.pace()==Pace::Preview5?"Gornergrat Bahn / 5x":"Gornergrat Bahn",Paper);
    if(!ui.tall)out.label({456.,25.,350.,19.},"ZERMATT     /     SWITZERLAND",Dim);
    out.rect(ui.close(),Panel);
    out.label({ui.width-132.,23.,99.,21.},"M    Close",Mint);
    out.hit(Close,ui.close());
    out.image(chart);

    // Distance bar, north arrow and inset legend.
    const double bar=AreaSide*50000./R48Chart::Span;
    const double sy=labels.scale.top,ny=labels.north.top;
    out.rect(labels.scale,Deep);
    out.label({46.,sy+5.,106.,17.},"500 m",Paper);
    out.rect({46.,sy+31.,bar,4.},Paper);
    out.rect({46.+bar*.5,sy+31.,bar*.5,4.},Amber);
    out.rect({46.,sy+27.,2.,8.},Paper);
    out.rect({46.+bar-2.,sy+27.,2.,8.},Paper);
    out.rect(labels.north,Deep);
    out.label({559.,ny+13.,21.,20.},"N",Paper);
    out.line({596.,ny+9.},{596.,ny+35.},3.,Mint);
    out.line({596.,ny+9.},{587.,ny+22.},3.,Mint);
    out.line({596.,ny+9.},{605.,ny+22.},3.,Mint);

    for(int s=0;s<NumStations;++s)
    {
        const bool active=selected==s;
        const bool here=choose && s==visit.platform;
        const Ink fill=active?Amber:here?Mint:Navy;
        const Ink type=active || here?Deep:Paper;
        const Point p=ui.pin(track.at(track.stop[s]));
        const auto plate=labels.names[s];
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
    out.disk(live,12.,Deep);
    out.disk(live,9.,Mint);
    out.disk(live,4.5,Deep);
    if(walk.active())
    {
        // A rose arrow for the player. If both positions coincide retain a
        // mint halo for the train. Edge leaders distinguish a marker pushed
        // in for readability from the exact position at the map boundary.
        const auto p=walk.mark;
        const auto tip=[&](double ahead,double right)
        {
            return Point{p.x+walk.forward.x*ahead-walk.forward.y*right,
                         p.y+walk.forward.y*ahead+walk.forward.x*right};
        };
        const bool same=std::hypot(live.x-p.x,live.y-p.y)<14.;
        if(walk.margin)
        {
            out.line(p,walk.anchor,5.,Deep);
            out.line(p,walk.anchor,2.5,Rose);
            out.disk(walk.anchor,2.,Rose);
        }
        if(same)
        {
            out.disk(live,13.,Deep);
            out.disk(live,11.,Mint);
        }
        out.disk(p,8.,Deep);
        out.disk(p,5.,Rose);
        for(double side:{-1.,1.})out.line(tip(9.,side*6.),tip(17.,0.),6.,Deep);
        for(double side:{-1.,1.})out.line(tip(9.,side*6.),tip(17.,0.),3.,Rose);
    }
    out.label({seriesX,seriesY,seriesW,21.},choose?"CHOOSE A DESTINATION":
              train.riding()?"YOUR JOURNEY":walk.active()?"ON FOOT     /     NEXT SERVICE":"NEXT SERVICE",Mint);
    out.label({seriesX,seriesY+24.,seriesW,18.},
              walk.active() && !visit.hazard?walk.proximity():status(train,track,visit),Paper);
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
        if(walk.station==s)out.rect({x,y,5.,tile.height},Rose);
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
    if(walk.active())
    {
        out.disk({seriesX+7.,baseY+51.},6.,Rose);
        const Text here=walk.outside?"You are outside the map":
            "You   /   Facing "+compass(visit.pedestrian.yaw);
        const Text units=walk.nearby.station>=0?"Station guide":"Direct distance";
        out.label({seriesX+22.,baseY+42.,seriesW-22.,18.},here+"   /   "+units,Paper);
    }
    else out.label({seriesX,baseY+42.,seriesW,18.},choose?"Close the map to wait or board":
              train.riding()?"The train keeps moving with this map open":"Select a station at the platform",Dim);
    if(!ui.tall)out.label({seriesX,baseY+73.,seriesW,16.},"Dashed line    /    Tunnel",Dim);
    const Text credits="\xc2\xa9 OpenStreetMap contributors     /     swisstopo     /     Copernicus DEM";
    out.label({20.,ui.height-32.,610.,16.},credits,Dim);
    return walk;
}
}
