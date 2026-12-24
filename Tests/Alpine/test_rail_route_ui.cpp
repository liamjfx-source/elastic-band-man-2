#include "R48RouteUI.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>

namespace
{
using namespace R48RouteUI;
int paints=0,hitTests=0;
bool overlaps(Area a,Area b)
{
    return a.left<b.left+b.width && a.left+a.width>b.left &&
           a.top<b.top+b.height && a.top+a.height>b.top;
}

struct Screen
{
    const Layout& layout;
    std::map<int,std::vector<Area>> hits;
    std::vector<Area> text;
    std::ostream* svg;
    std::size_t lineCount=0;
    Screen(const Layout& ui,std::ostream* preview):layout(ui),svg(preview){}
    Text color(Ink c)
    {
        std::ostringstream string;
        string<<"#"<<std::hex<<std::setfill('0')<<std::setw(6)<<c;
        return string.str();
    }
    void inside(Area r) const
    {
        assert(r.width>0. && r.height>0. && r.left>=0. && r.top>=0. &&
               r.left+r.width<=layout.width && r.top+r.height<=layout.height);
    }
    void hit(int action,Area r)
    {
        inside(r);
        assert(action>=0 && action<=Close);
        for(const auto& pair:hits)for(auto region:pair.second)if(pair.first!=action)
            assert(!overlaps(r,region));
        hits[action].push_back(r);
    }
    void label(Area r,const Text& copy,Ink c)
    {
        if(copy.empty())return;
        inside(r);
        for(auto old:text)if(overlaps(r,old))
        {
            std::fprintf(stderr,"text overlap %s %.2f %.2f with %.2f %.2f\n",
                         copy.c_str(),r.left,r.top,old.left,old.top);
            assert(false);
        }
        text.push_back(r);
        if(!svg)return;
        const double em=std::min(r.height*.98,r.width/((r.height>20.?.69:.61)*static_cast<double>(copy.size())));
        *svg<<"<text x='"<<r.left<<"' y='"<<r.top+.5*r.height+.36*em<<"' font-size='"<<em
            <<"' fill='"<<color(c)<<"' font-weight='"<<(r.height>20.?700:500)<<"'>"<<copy<<"</text>\n";
    }
    void image(Area r)
    {
        inside(r);
        if(svg)*svg<<"<image xlink:href='R48.png' x='"<<r.left<<"' y='"<<r.top
                   <<"' width='"<<r.width<<"' height='"<<r.height<<"'/>\n";
    }
    void rect(Area r,Ink c)
    {
        inside(r);
        if(svg)*svg<<"<rect x='"<<r.left<<"' y='"<<r.top<<"' width='"<<r.width<<"' height='"
                   <<r.height<<"' fill='"<<color(c)<<"'/>\n";
    }
    void disk(Point p,double radius,Ink c)
    {
        inside({p.x-radius,p.y-radius,2.*radius,2.*radius});
        if(svg)*svg<<"<circle cx='"<<p.x<<"' cy='"<<p.y<<"' r='"<<radius<<"' fill='"<<color(c)<<"'/>\n";
    }
    void line(Point a,Point b,double weight,Ink c)
    {
        ++lineCount;
        if(svg)*svg<<"<line x1='"<<a.x<<"' y1='"<<a.y<<"' x2='"<<b.x<<"' y2='"<<b.y
                   <<"' stroke-width='"<<weight<<"' stroke='"<<color(c)<<"'/>\n";
    }
};
void observe(const Layout& ui,const Line& track,const Service& train,Visit v,std::ostream* preview=nullptr)
{
    Screen scene(ui,preview);
    if(preview)*preview<<"<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' font-family='DejaVu Sans' width='"
        <<ui.width<<"' height='"<<ui.height<<"' viewBox='0 0 "<<ui.width<<" "<<ui.height<<"'>\n";
    const auto moment=train.distance(),left=train.remaining();
    const auto actual=paint(scene,ui,track,train,v);
    if(preview)*preview<<"</svg>\n";
    assert(train.distance()==moment && train.remaining()==left);
    const auto walk=!v.canChoose(train) && !train.riding()?locate(ui,track,v.pedestrian):Locator{};
    assert(actual.station==walk.station && actual.nearby.station==walk.nearby.station &&
           actual.mark.x==walk.mark.x && actual.mark.y==walk.mark.y &&
           actual.forward.x==walk.forward.x && actual.forward.y==walk.forward.y &&
           actual.outside==walk.outside && actual.margin==walk.margin);
    assert(scene.hits.at(Close).size()==1 && scene.lineCount==(walk.active()?(walk.margin?15u:13u):9u));
    assert(ui.k>0. && ui.left>0. && ui.top>0.);
    for(int i=0;i<NumStations;++i)
    {
        const auto point=ui.pin(track.at(track.stop[i]));
        const bool enabled=v.canChoose(train) && i!=v.platform;
        assert(scene.hits.count(i)==(enabled?1u:0u));
        if(!enabled)continue;
        assert(scene.hits.at(i).size()==3);
        assert(scene.hits.at(i)[0].contains(point.x,point.y));
        for(const auto& zone:scene.hits.at(i))
        {
            const double x=ui.left+(zone.left+.5*zone.width)*ui.k;
            const double y=ui.top+(zone.top+.5*zone.height)*ui.k;
            assert(zone.contains((x-ui.left)/ui.k,(y-ui.top)/ui.k));
            ++hitTests;
        }
    }
    ++paints;
}

int locations=0;
void pedestrians(const Line& track)
{
    const Layout ui(1440.,900.);
    const auto paper=ui.map();
    const auto world=[&](double x,double y)
    {
        return Position{R48Chart::Left+R48Chart::Span*(x-paper.left)/AreaSide,
                        R48Chart::Top+R48Chart::Span*(y-paper.top)/AreaSide,0.};
    };
    Service train;
    assert(train.start(track));
    Visit v{-1,-1,12,false,{true,-1}};
    assert(!locate(ui,track,v.pedestrian).active());
    const double bad=std::numeric_limits<double>::quiet_NaN();
    assert(!locate(ui,track,{{1.,bad,0.},0.,true}).active());
    assert(!locate(ui,track,{{},bad,true}).active());
    assert(!locate(ui,track,{{-2.e6,0.,0.},0.,true}).active());
    assert(!locate(ui,{},{{},0.,true}).active());
    assert(compass(0.)=="E" && compass(90.)=="S" && compass(180.)=="W" && compass(-90.)=="N");
    assert(compass(22.4)=="E" && compass(22.6)=="SE" && compass(-22.6)=="NE" &&
           compass(135.)=="SW" && compass(-135.)=="NW" && compass(720.)=="E");
    for(int s=0;s<NumStations;++s)
    {
        const auto pose=track.station(s);
        for(double side:{-1.,1.})
        {
            v.pedestrian={pose.platform(side*182.,324.),pose.yaw,true};
            auto pin=locate(ui,track,v.pedestrian);
            assert(pin.station==s && pin.nearby.station==s && pin.nearby.side==(side>0.?1:-1));
            assert(pin.proximity().find(side>0.?"Door A":"Door B")!=Text::npos);
        }
        v.pedestrian={pose.platform(1230.,2060.,-58.),pose.yaw,true};
        auto pin=locate(ui,track,v.pedestrian);
        assert(pin.nearby.station==s && pin.nearby.aim==EBMRailPlatforms::Aim::Platform);
        assert(pin.proximity().find("Platform   17 m")!=Text::npos);
        v.pedestrian={pose.platform(760.,2040.,-58.),pose.yaw,true};
        assert(locate(ui,track,v.pedestrian).nearby.aim==EBMRailPlatforms::Aim::Ramp);
        for(const auto p:{pose.platform(485.,-375.),pose.platform(-650.,905.,-58.),
                          pose.platform(475.,415.,210.),pose.platform(475.,415.,-340.)})
        {
            v.pedestrian={p,pose.yaw,true};
            const auto far=locate(ui,track,v.pedestrian);
            assert(far.station==s && far.nearby.station==-1 && far.proximity().find("Nearest")==0);
        }
    }
    // The hotel accommodation reference is a coordinate only.
    v.pedestrian={{-50051.,-117359.,-113000.},24.,true};
    const auto hotel=locate(ui,track,v.pedestrian);
    assert(hotel.station==1 && std::abs(hotel.metres-481.60)<.01 &&
           hotel.proximity()=="Nearest   /   Findelbach   482 m" && !hotel.outside);
    const auto hotelXY=ui.pin(v.pedestrian.feet);
    assert(std::hypot(hotelXY.x-hotel.mark.x,hotelXY.y-hotel.mark.y)<1.e-8);
    for(int x=-46;x<=704;x+=5)
    for(int y=0;y<=760;y+=5)
    {
        v.pedestrian={world(x,y),double(x-y),true};
        const auto foot=locate(ui,track,v.pedestrian);
        assert(foot.active() && foot.station<NumStations && foot.metres>=0.);
        const auto ideal=ui.pin(v.pedestrian.feet);
        assert(std::abs(ideal.x-x)<1.e-6 && std::abs(ideal.y-y)<1.e-6);
        if(std::abs(x-330)!=310 && std::abs(y-382)!=310)
            assert(foot.outside==(x<20 || x>640 || y<72 || y>692));
        if(!foot.margin)assert(std::hypot(ideal.x-foot.mark.x,ideal.y-foot.mark.y)<1.e-6);
        const auto anchor=foot.anchor;
        assert(anchor.x>=22.-1.e-6 && anchor.x<=638.+1.e-6 && anchor.y>=74.-1.e-6 && anchor.y<=690.+1.e-6);
        if(foot.outside)
        {
            const auto dx=ideal.x-foot.mark.x,dy=ideal.y-foot.mark.y;
            assert(foot.forward.x*dx+foot.forward.y*dy>0.);
            assert(std::abs(foot.forward.x*dy-foot.forward.y*dx)<1.e-6);
        }
        else
        {
            assert(std::abs(foot.forward.x-std::cos((x-y)/DegPerRad))<1.e-6);
            assert(std::abs(foot.forward.y-std::sin((x-y)/DegPerRad))<1.e-6);
        }
        train.advance(.47);
        const MapLabels style(ui,track,foot,ui.pin(track.at(train.distance())));
        assert(!foot.covers(style.scale) && !foot.covers(style.north));
        for(int i=0;i<NumStations;++i)
        {
            if(foot.covers(style.names[i]))
                std::fprintf(stderr,"overlap %d at (%d, %d) train (%.1f, %.1f)\n",i,x,y,
                    ui.pin(track.at(train.distance())).x,ui.pin(track.at(train.distance())).y);
            assert(!foot.covers(style.names[i]));
            assert(!overlaps(style.scale,style.names[i]) && !overlaps(style.north,style.names[i]));
            for(int j=0;j<i;++j)assert(!overlaps(style.names[i],style.names[j]));
        }
        if(x%30==4 && y%30==0)observe(ui,track,train,v);
        ++locations;
    }
    std::printf("PASS %d player positions including overlapping names, off-map arrows and all station approaches.\n",
                locations);
}

void views(const Line& track)
{
    for(double w:{320.,390.,460.,640.,900.,1024.,1280.,1440.,1920.,2560.,3840.})
    for(double h:{360.,480.,720.,812.,900.,1080.,2160.})
    {
        const Layout ui(w,h);
        Service line;
        Visit v{-1,-1,12,false,{true,-1}};
        assert(line.start(track));
        observe(ui,track,line,v);
        v.pedestrian={track.station(0).platform(1230.,2060.,-58.),72.,true};
        observe(ui,track,line,v);
        v.pedestrian={{-985000.,767000.,14000.},-200.,true};
        observe(ui,track,line,v);
        assert(detail(line,track,v,0)=="Open 00:24" && detail(line,track,v,5)=="In 33:24");
        for(int a=0;a<NumStations;++a)
        for(int b=0;b<NumStations;++b)
        {
            if(a==b)continue;
            assert(line.waitFor(a,b,true)==Result::Accepted);
            v.platform=a;v.selected=b;v.cash=12;v.hazard=false;
            assert(detail(line,track,v,a)=="You are here");
            assert(detail(line,track,v,b).substr(0,5)=="Ride ");
            observe(ui,track,line,v);
            v.hazard=true;
            assert(status(line,track,v)=="Stand clear of the track");
            observe(ui,track,line,v);
            v.hazard=false;
            assert(line.board(a,b,v.cash,true,true)==Result::Accepted);
            v.platform=-1;
            observe(ui,track,line,v);
            line.advance(120.);
            observe(ui,track,line,v);
            assert(detail(line,track,v,b).substr(0,3)=="In ");
            assert(line.skip()==Result::Accepted);
            assert(detail(line,track,v,b)=="Arrived");
            observe(ui,track,line,v);
            assert(line.exit(v.cash,true)==Result::Accepted);
        }
        v={4,0,0,false,{true,4}};
        observe(ui,track,line,v);
        v.pedestrian={track.station(0).platform(1230.,2060.,-58.),72.,true};
        observe(ui,track,line,v);
        v.pedestrian={{-985000.,767000.,14000.},-200.,true};
        observe(ui,track,line,v);
        assert(detail(line,track,v,0)=="Return paid");
        assert(detail(line,track,v,5)=="Return only");
        v={0,5,0,false,{true,-1}};
        assert(detail(line,track,v,5)=="No fare");
    }
}
}
int main(int argc,char** argv)
{
    const auto track=EBMRailData::makeLine();
    assert(length(100000.)=="1.0 km" && length(0.)=="0.0 km");
    assert(length(track.stop[5]-track.stop[0])=="9.4 km");
    assert(altitude(track.at(track.stop[0]))=="1605 m" && altitude(track.at(track.stop[5]))=="3089 m");
    assert(R48RouteUI::time(1980.)=="33:00");
    views(track);
    pedestrians(track);
    {
        Service run;
        int purse=12;
        assert(run.start(track));
        for(int s:{0,5})
        {
            assert(run.waitFor(s,5-s,true)==Result::Accepted);
            assert(run.board(s,5-s,purse,true,true)==Result::Accepted);
            run.advance(s?1200.:1150.);
            assert(run.station()==2 && run.velocity()*run.way()>0. && run.arrivals()==(s?8u:2u));
            std::printf("Map sample %d, travelled %.2f cm from Zermatt\n",s,run.distance()-track.stop[0]);
            if(!s)assert(run.skip()==Result::Accepted);
            else run.advance(2000.);
            assert(run.requestedExit() && run.exit(purse,true)==Result::Accepted);
        }
        std::printf("Summit %.2f cm from Zermatt\n",track.stop[5]-track.stop[0]);
        assert(purse==8 && run.arrivals()==10);
    }
    if(argc==2)
    {
        const Text root=argv[1];
        const Layout wide(1440.,900.),tall(400.,820.);
        std::ofstream from(root+"/Station.svg"),ride(root+"/Riding.svg"),phone(root+"/Portrait.svg");
        Service line;
        Visit v{0,5,12,false,{true,-1}};
        assert(line.start(track));
        std::ofstream walk(root+"/Walk.svg"),edge(root+"/Edge.svg");
        Visit foot{-1,-1,12,false,{true,-1},{{-50051.,-117359.,-113000.},24.,true}};
        observe(wide,track,line,foot,&walk);
        foot.pedestrian={{-370000.,186000.,13000.},-145.,true};
        observe(tall,track,line,foot,&edge);
        assert(walk && edge);
        observe(wide,track,line,v,&from);
        observe(tall,track,line,v,&phone);
        assert(line.board(0,5,v.cash,true,true)==Result::Accepted);
        v.platform=-1;
        line.advance(1150.);
        assert(length(line.distance()-track.stop[0])=="5.4 km");
        observe(wide,track,line,v,&ride);
        assert(from && ride && phone);
    }
    std::printf("PASS %d map layouts and %d screen hits across 77 viewport sizes and 30 station pairs.\n",
                paints,hitTests);
}
