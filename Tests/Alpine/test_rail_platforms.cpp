#include "RailPlatforms.h"
#include "RailData.h"
#include "RailTickets.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace EBMRailPlatforms;

namespace
{
int checks=0,marks=0,readings=0;
bool overlap(const Part& a,const Part& b)
{
    return std::abs(a.x-b.x)+1.e-6<(a.length+b.length)*.5 &&
           std::abs(a.y-b.y)+1.e-6<(a.width+b.width)*.5 &&
           std::abs(a.z-b.z)+1.e-6<(a.height+b.height)*.5;
}

double luminance(Paint paint)
{
    const auto rgb=Colour[static_cast<unsigned>(paint)];
    const auto channel=[rgb](unsigned shift)
    {
        const double x=static_cast<double>((rgb>>shift)&255u)/255.;
        return x<.04045 ? x/12.92:std::pow((x+.055)/1.055,2.4);
    };
    return .2126*channel(16)+.7152*channel(8)+.0722*channel(0);
}

void physical(const Line& track)
{
    const auto built=EBMRailData::buildStructures();
    for(const auto paint:{Paint::White,Paint::Jade})
    {
        const double ratio=(luminance(paint)+.05)/(luminance(Paint::Screen)+.05);
        assert(ratio>=6.);
        std::printf("Source swatch contrast %.2f:1. ",ratio);
    }
    for(int k=0;k<NumStations;++k)
    {
        const auto pose=track.station(k);
        auto roof=pose;
        roof.point.z+=58.;
        const EBMRailMotion::Basis deck(roof);
        std::vector<Part> existing;
        int beams=0;
        for(const auto& box:built)
        {
            const auto p=deck.local({box.x,box.y,box.z});
            if(std::abs(p.x)>2200. || p.y<163. || p.y>699.)continue;
            // Parallel station boxes and their bars, in the actual deck frame.
            if(std::abs(pose.yaw-box.yaw)>.001 || std::abs(pose.pitch-box.pitch)>.001 ||
               std::abs(box.roll)>.001)continue;
            existing.push_back({Paint::Frame,p.x,p.y,p.z,box.length,box.width,box.height});
            if(std::abs(p.y-Fascia)<.0001 && std::abs(p.z-313.)<.0001 &&
               box.height==28. && box.width==20.)++beams;
        }
        assert(beams==1);
        std::vector<Part> pieces;
        for(auto item:Sign)
        {
            item.x+=platformCentre(k);
            assert(item.z-.5*item.height>=219.);
            for(const auto& old:existing)assert(!overlap(item,old));
            for(const auto& other:pieces)assert(!overlap(item,other));
            bool contact=false;
            auto probe=item;
            probe.height+=.01;
            probe.width+=.01;
            for(const auto& old:existing)if(overlap(probe,old))contact=true;
            for(const auto& old:pieces)if(overlap(probe,old))contact=true;
            assert(contact);
            pieces.push_back(item);
        }
        assert(FaceY<504. && NameZ+10.<282. && ClockZ-9.>221.);
        int backing=0,top=0;
        markings(pose.pitch,[&](const Part& item)
        {
            ++marks;
            const bool raised=item.paint==Paint::White || item.paint==Paint::Jade;
            assert(std::abs(item.z-item.height*.5-(raised?.20:0.))<1.e-7);
            assert(item.z+item.height*.5<.541);
            if(item.paint==Paint::Screen)++backing;
            if(raised)
            {
                ++top;
                // Sum the exact intersection areas of disjoint undercoats.
                // An L-shaped corner spans the joint of two pieces.
                double covered=0.;
                for(const auto& base:pieces)
                {
                    if(base.paint!=Paint::Screen || base.z>.11)continue;
                    const auto length=[](double x,double w,double y,double h)
                    {
                        return std::max(0.,std::min(x+w*.5,y+h*.5)-std::max(x-w*.5,y-h*.5));
                    };
                    covered+=length(item.x,item.length,base.x,base.length)*
                             length(item.y,item.width,base.y,base.width);
                }
                assert(std::abs(item.width*item.length-covered)<1.e-6);
            }
            for(const auto& old:existing)assert(!overlap(item,old));
            for(const auto& other:pieces)assert(!overlap(item,other));
            for(double x:{-.5,.5})for(double y:{-.5,.5})
            {
                const auto foot=deck.world({item.x+x*item.length,item.y+y*item.width,0.});
                const auto on=EBMRailMotion::Basis({pose.point,pose.yaw,0.}).local(foot);
                assert(eligible(on.x,on.y,0.) && !obstructs(on.x,on.y,0.));
                assert((pose.platform(on.x,on.y)-foot).length()<.001);
                const auto cue=nearest(track,foot);
                assert(cue.station==k && cue.side==(on.x>0?1:-1) && cue.metres<2.9);
                ++checks;
            }
            pieces.push_back(item);
        });
        assert(backing==32 && top==32 && marks==(k+1)*86);
        for(int direction:{-1,1})
        {
            const auto destination=pose.platform(direction*Door,Waiting);
            // Same floor position as the launch and regular disembark.
            const auto cue=nearest(track,destination);
            assert(cue.side==direction && cue.metres<.001 && cue.station==k);
            assert(gate(direction)==(direction==1?'A':'B'));
            for(double dx:{-1490.,0.,220.,255.})for(double y:{230.,338.,486.,520.,610.})
            {
                const auto probe=pose.platform(direction*(Door+dx),y);
                const auto result=nearest(track,probe);
                assert(result.station==k && result.delta.finite());
                assert((probe+result.delta-pose.platform(result.side*Door,Waiting)).length()<.001);
                ++checks;
            }
        }
        for(double y:{-520.,0.,99.,140.,800.})
            assert(nearest(track,pose.platform(0.,y)).station==-1);
        assert(nearest(track,pose.platform(0.,360.,500.)).station==-1);
    }
    for(int x=-2150;x<=2150;x+=5)for(int y=60;y<=700;y+=2)for(int z:{-171,-50,-28,0,28,50,171})
    {
        const bool accessible=y>=225 && y<=492 && std::abs(z)<=28 && std::abs(std::abs(x)-485)<=260;
        const bool edge=y>98 && y<206 && std::abs(std::abs(x)-485)<127 && std::abs(z)<170;
        assert(eligible(x,y,z)==accessible && obstructs(x,y,z)==edge && !(accessible && edge));
        ++checks;
    }
    assert(nearest(track,{std::numeric_limits<double>::quiet_NaN(),0.,0.}).station<0);
    assert(nearest(Line{},{}).station<0);
}

void timetable(const Line& track)
{
    Service train;
    assert(departure(train,0,false).state==State::Unknown && train.start(track));
    assert(departure(train,-1,false).state==State::Unknown);
    assert(departure(train,6,false).state==State::Unknown);
    assert(departure(train,0,true).state==State::Held);
    const Notice initial{5,24,State::Boarding};
    assert(departure(train,0,false)==initial);
    assert(departure(train,5,false).seconds==2004);
    int directionSeen[NumStations][2]={};
    for(int i=0;i<16100;++i)
    {
        const auto distance=train.distance(),left=train.remaining();
        for(int s=0;s<NumStations;++s)
        {
            const auto value=departure(train,s,false);
            assert(value.end==0 || value.end==5);
            assert(value.end!=s);
            ++directionSeen[s][value.end==5?1:0];
            if(value.state==State::Due)
            {
                const auto offer=EBMRailTickets::quote(train,track,s,value.end);
                assert(offer.available() && offer.board>0.);
                const int n=static_cast<int>(std::ceil(offer.board-1.e-7));
                assert(n==value.seconds && value.seconds<=4008);
                // Probe both sides of the advertised opening. The real
                // journey clock, fare and train position must not change.
                auto replay=train;
                replay.advance(std::max(0.,offer.board-1.e-6));
                assert(!replay.serves(s,value.end));
                replay.advance(2.e-6);
                assert(replay.serves(s,value.end) && replay.velocity()==0.);
            }
            else
            {
                assert(train.station()==s);
                if(train.phase()==Phase::Open)
                    assert(value.state==State::Boarding && value.seconds==std::ceil(left-1.e-7));
                else if(train.phase()==Phase::Opening)assert(value.state==State::Opening);
                else assert(train.phase()==Phase::Closing && value.state==State::Closing);
            }
            assert(train.distance()==distance && train.remaining()==left && !train.riding());
            ++readings;
        }
        train.advance(.25);
    }
    for(int i=0;i<NumStations;++i)
    {
        assert((directionSeen[i][0]>0)==(i>0));
        assert((directionSeen[i][1]>0)==(i<NumStations-1));
    }
    assert(train.start(track));
    train.advance(24.5);
    assert(departure(train,0,false).state==State::Closing);
    train.threshold(true);
    assert(departure(train,0,false).state==State::Opening);
    train.advance(1.);
    for(int i=0;i<NumStations;++i)assert(departure(train,i,false).state==State::Held);
    train.threshold(false);
    assert(departure(train,0,false)==initial);
    int balance=12;
    assert(train.board(0,2,balance,true,true)==Result::Accepted);
    assert(departure(train,2,false).state==State::Due);
    assert(departure(train,3,false).state==State::Unknown);
    assert(train.skip()==Result::Accepted);
    assert(departure(train,2,false).state==State::Alighting);
    assert(train.exit(balance,false)==Result::Unsafe && departure(train,3,false).state==State::Held);
    assert(train.exit(balance,true)==Result::Accepted);
    assert(departure(train,2,false).state==State::Boarding && departure(train,3,false).state==State::Due);
    assert(train.waitFor(2,0,true)==Result::Accepted && departure(train,2,false).end==0);
    assert(train.board(2,0,balance,true,true)==Result::Accepted && train.skip()==Result::Accepted);
    assert(departure(train,0,false).end==5 && train.exit(balance,true)==Result::Accepted);
    assert(departure(train,0,false)==initial && balance==8);
}
}

int main()
{
    const auto track=EBMRailData::makeLine();
    physical(track);
    timetable(track);
    std::printf("PASS %d platform marks, %d alignment and availability checks, %d live timetable readings.\n",
                marks,checks,readings);
}
