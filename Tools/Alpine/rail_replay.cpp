// Off-engine inspection of the exact C++ service and geometry used by UE.
// Boxes and poses use Unreal coordinates (centimetres, +Y south).
#include "RailData.h"
#include "RailCoach.h"
#include "RailBoards.h"
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

namespace
{
template<class T>
void box(const T& b, int part)
{
    std::cout<<part<<'\t'<<static_cast<int>(b.finish)<<'\t'<<b.x<<'\t'<<b.y<<'\t'<<b.z<<'\t'
        <<b.length<<'\t'<<b.width<<'\t'<<b.height<<'\t'<<b.yaw<<'\t'<<b.pitch<<'\t'<<b.roll<<'\n';
}
void frame(const EBMAlpine::Line& line,const EBMAlpine::Service& train,double clock)
{
    const double d=train.distance();
    const auto p=line.at(d);
    const auto a=line.coach(d,true),b=line.coach(d,false),m=line.centre(d);
    std::cout<<clock<<'\t'<<d<<'\t'<<train.velocity()<<'\t'<<train.door()
       <<'\t'<<train.station()<<'\t'<<train.arrivals()<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z
       <<'\t'<<a.yaw<<'\t'<<a.pitch<<'\t'<<b.yaw<<'\t'<<b.pitch<<'\t'<<m.yaw<<'\t'<<m.pitch<<'\n';
}
}

int main(int argc,char** argv)
{
    using namespace EBMAlpine;
    std::cout<<std::fixed<<std::setprecision(6);
    const auto line=EBMRailData::makeLine();
    Service train;
    if (argc<2 || !train.start(line)) return 2;
    const std::string task(argv[1]);
    if (task=="civil") { for (const auto& b:EBMRailData::buildStructures()) box(b,-1); return 0; }
    if (task=="coach") { for (const auto& b:EBMCoach::build()) box(b,b.part); return 0; }
    if (task=="panels")
    {
        for (const auto& b:EBMRailBoards::Panels)
            std::cout<<b.x<<'\t'<<b.y<<'\t'<<b.z<<'\t'<<b.depth<<'\t'<<b.width<<'\t'
                     <<b.height<<'\t'<<b.rgb<<'\n';
        return 0;
    }
    int wallet=12;
    if (task=="dispatch")
    {
        // QA console. Verbs are deterministic calls to the game model.
        std::string op;
        int platform=0,destination=5;
        while (std::cin>>op)
        {
            Result r=Result::Accepted;
            if (op=="to") { if (!(std::cin>>destination)) return 2; }
            else if (op=="wait") r=train.waitFor(platform,destination,true);
            else if (op=="board") r=train.board(platform,destination,wallet,true,true);
            else if (op=="skip") r=train.skip();
            else if (op=="off") { r=train.exit(wallet,true); if (r==Result::Accepted) platform=train.station(); }
            else if (op=="ride") { double time; if (!(std::cin>>time)) return 2; train.advance(time); }
            else if (op=="quit") return 0;
            else if (op!="status") return 2;
            std::cout<<op<<" | "<<(r==Result::Accepted?"accepted":"refused")
                     <<" | "<<Names[train.station()]<<" > "<<Names[train.next()]
                     <<" | "<<(train.riding()?"aboard":"platform")<<" | GBP "<<wallet
                     <<" | "<<std::abs(train.velocity())*.036<<" km/h | door "<<train.door()<<"\n";
        }
        return 0;
    }
    if ((task!="frames" && task!="boards") || argc!=6) return 2;
    const int from=std::atoi(argv[2]),to=std::atoi(argv[3]),fps=std::atoi(argv[4]);
    const double duration=std::atof(argv[5]);
    if (fps<1 || fps>120 || !std::isfinite(duration) || duration<0. || duration>2300. ||
        train.waitFor(from,to,true)!=Result::Accepted ||
        train.board(from,to,wallet,true,true)!=Result::Accepted) return 2;
    // Preserve 2.5 seconds of the boarding dwell before departure.
    train.advance(train.remaining()-2.5);
    for (int i=0; i<=static_cast<int>(std::ceil(fps*duration)); ++i)
    {
        if (task=="frames") frame(line,train,static_cast<double>(i)/fps);
        else
        {
            const auto board=EBMRailBoards::read(train);
            std::cout<<i<<'\t'<<board.station<<'\t'<<board.seconds<<'\t'
                     <<static_cast<int>(board.state)<<'\t'<<Names[board.station]<<'\n';
        }
        if (train.requestedExit()) break;
        train.advance(1./fps);
    }
    return 0;
}
