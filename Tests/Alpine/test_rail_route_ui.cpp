#include "R48RouteUI.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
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
    paint(scene,ui,track,train,v);
    if(preview)*preview<<"</svg>\n";
    assert(train.distance()==moment && train.remaining()==left);
    assert(scene.hits.at(Close).size()==1 && scene.lineCount==9);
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
