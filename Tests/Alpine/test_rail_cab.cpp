#include "R48Cab.h"
#include "R48StockFormat.h"
#include "R48ViewTour.h"
#include "RailCamera.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>
#include <set>
#include <string>

namespace
{
using namespace R48Cab;
void sections(const char* file)
{
    std::ifstream f(file,std::ios::binary);
    std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};
    R48StockFormat::Data train;
    assert(train.decode(data.data(),data.size()));
    std::set<std::uint32_t> before,after;
    int layers=0;
    std::size_t faces[2][3]{};
    for(const auto& part:train.sections)
    {
        auto p=part.part,c=part.paint,k=part.kind;
        before.insert(material(p,c,k,false));
        after.insert(material(p,c,k,true));
        if(cover(p,c,k) || emitter(p,c,k))
        {
            assert(p<2);
            faces[p][c==White ? 0:c==Red ? 1:2]+=part.indices.size()/3;
            for(const auto& v:part.points)assert(static_cast<double>(v.x)*sign(static_cast<int>(p))>1644.);
            ++layers;
        }
    }
    assert(before.size()==63 && after.size()==65 && layers==6);
    for(auto& frame:faces)assert(frame[0]==884 && frame[1]==192 && frame[2]==708);
}

void coverage(const EBMAlpine::Line& line,const EBMRailLamps::Lighting& spans)
{
    for(int way:{-1,1})
    {
        const int cab=way==1?0:1;
        const double start=way==1?line.stop.front():line.stop.back();
        double last=32.;
        int patches=0,blends=0;
        double previous=0.;
        assert(treatment(spans,start,0)==0.);
        assert(treatment(spans,std::numeric_limits<double>::infinity(),way)==0.);
        for(double m=0.;m<line.stop.back()-line.stop.front();m+=10.)
        {
            const double d=start+way*m;
            const State a=power(spans,d,way,cab);
            const State b=power(spans,d,way,1-cab);
            assert(a.WhiteGlow==2.5f && a.RedGlow==0.f && a.Beam>=32. && a.Beam<=520.001);
            assert(b.WhiteGlow==0.f && b.RedGlow==3.6f && b.Beam==0.);
            assert(std::abs(a.Beam-last)<6.67);
            if(a.Beam>32. && last<=32.)++patches;
            last=a.Beam;
            const double grade=treatment(spans,d,way);
            assert(grade>=0. && grade<=1. && std::abs(grade-previous)<.0137);
            if(grade>0. && previous==0.)++blends;
            previous=grade;
        }
        assert(last==32. && patches==5 && previous==0. && blends==5);
        assert(CabEv<0.f && CabEv>=-1.f && CabBloom>=0.f && CabBloom<=.2f &&
               CabContrast>1.f && CabContrast<=1.15f);
        for(const auto& span:spans.covers)
        {
            const double d=(span.start+span.end)*.5-way*(LensX+900.);
            assert(power(spans,d,way,cab).Beam>245.);
        }
        assert(power(spans,start,0,cab).Beam==0.);
        assert(power(spans,std::numeric_limits<double>::quiet_NaN(),way,cab).Beam==0.);
        assert(power(spans,start,way,3).RedGlow==0.f);
    }
}

void itinerary(const EBMAlpine::Line& track,const EBMRailLamps::Lighting& lights)
{
    using namespace EBMRailViews;
    using namespace EBMAlpine;
    Service train;
    int cash=12;
    assert(train.start(track) && !cabAdvance(train,1));
    assert(train.board(0,5,cash,true,true)==Result::Accepted);
    std::set<std::string> names;
    int cabShots=0,head=0,red=0;
    for(int j=0;j<Count;++j)
    {
        const auto& item=Lamps[j];
        assert(names.insert(item.name).second);
        if(j==0)continue;
        assert(cabAdvance(train,j));
        const int way=train.way();
        const auto front=power(lights,train.distance(),way,way>0?0:1);
        if(item.view==Windscreen)++cabShots;
        else if(item.view==Uphill || item.view==Valley)
        {
            if(leading(item.view==Uphill?0:1,way))++head;
            else ++red;
        }
        if(item.view==Windscreen)
        {
            const double grade=treatment(lights,train.distance(),way);
            assert(grade==(j==4?1.:0.));
        }
        if(j==4)assert(front.Beam>500.);
        else assert(front.Beam==32.);
        assert((train.velocity()>0.)==(j==4));
    }
    assert(head==3 && red==2 && cabShots==3 && train.way()==-1 && train.requestedExit());
    assert(train.exit(cash,true)==Result::Accepted && cash==10);
}

void rays()
{
    for(const int way:{-1,1})
    {
        const auto at=eye(way);
        for(int u=-16;u<=16;++u)for(int v=-12;v<=12;++v)
        {
            EBMRailCamera::Head optic;
            optic.input(3,u*16.,v*16.,0.,0.,0.,0.,.016);
            optic.advance(1.);
            const double p=pitch(optic.pitch())/EBMAlpine::DegPerRad;
            const double w=yaw(optic.yaw())/EBMAlpine::DegPerRad;
            std::printf("%d %.2f %.2f %.2f %.7f %.7f %.7f\n",way,at.x,at.y,at.z,
                        way*240.*std::cos(p)*std::cos(w),way*240.*std::cos(p)*std::sin(w),
                        240.*std::sin(p));
        }
    }
}
}

int main(int argc,char** argv)
{
    assert(argc>=2);
    const auto line=EBMRailData::makeLine();
    EBMRailLamps::Lighting spans;
    assert(line.ready && spans.fit(line));
    sections(argv[1]);
    coverage(line,spans);
    itinerary(line,spans);
    if(argc==3 && std::string(argv[2])=="--rays")rays();
    else std::puts("PASS measured covers, 65 material instances, two directions, five portals and ten cab images planned.");
}
