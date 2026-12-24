// Off-engine inspection of the exact C++ service and geometry used by UE.
// Boxes and poses use Unreal coordinates (centimetres, +Y south).
#include "RailData.h"
#include "RailCoach.h"
#include "RailBoards.h"
#include "RailEntrance.h"
#include "RailEnds.h"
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
    if (task=="termini")
    {
        for(int i:{0,NumStations-1})
        {
            if(!EBMRailEnds::build(line,i,[](const EBMRailEnds::Part& piece)
            {
                const auto tint=EBMRailEntrance::Tints[static_cast<int>(piece.paint)];
                const auto p=piece.pose.point;
                std::cout<<-2<<'\t'<<tint<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z<<'\t'
                         <<piece.size.x<<'\t'<<piece.size.y<<'\t'<<piece.size.z<<'\t'
                         <<piece.pose.yaw<<'\t'<<piece.pose.pitch<<"\t0\n";
            }))return 2;
        }
        return 0;
    }
    if (task=="stations")
    {
        // Walk-up view on arrival at each station. All static placements
        // are the same ones submitted to the engine's instanced meshes.
        namespace Hall=EBMRailEntrance;
        namespace Stops=EBMRailPlatforms;
        for(int i=0;i<NumStations;++i)
        {
            const auto pose=line.station(i);
            const EBMRailMotion::Basis local(pose);
            const auto top=[&](double x,double y,double z)
            {
                return local.world({x,y,z})+Position{0.,0.,58.};
            };
            const auto add=[](auto item,std::uint32_t code,Position origin,double yaw,double slope)
            {
                std::cout<<-2<<'\t'<<code<<'\t'<<origin.x<<'\t'<<origin.y<<'\t'<<origin.z<<'\t'
                         <<item.length<<'\t'<<item.width<<'\t'<<item.height<<'\t'
                         <<yaw<<'\t'<<slope<<"\t0\n";
            };
            const auto detail=[&](const Stops::Part& b,double base)
            {
                add(b,Stops::Colour[static_cast<int>(b.paint)],top(b.x+base,b.y,b.z),pose.yaw,pose.pitch);
            };
            for(auto item:Stops::Sign)detail(item,Stops::platformCentre(i));
            Stops::markings(pose.pitch,[&](Stops::Part item){detail(item,0.);});
            Hall::build(pose,i,[&](const Hall::Part& b)
            {
                add(b,Hall::Tints[static_cast<int>(b.paint)],Hall::mount(pose,b.x,b.y,b.z),pose.yaw,0.);
            });
            // On-foot still at the first fully open frame of this call.
            auto atStop=train;
            if(i!=0 && atStop.waitFor(i,i==5?0:5,true)!=Result::Accepted)return 2;
            const auto dep=Stops::departure(atStop,i,false);
            if(dep.state!=Stops::State::Boarding)return 2;
            std::cout<<"#pose\t";
            frame(line,atStop,0.);
            const std::string destination=Names[dep.end];
            const std::string notice="CLOSES   00:"+std::to_string(dep.seconds);
            const auto text=[&](const std::string& words,Position at,int face,double grade,
                                double size,double limit,int code=0xf6f7ea)
            {
                std::cout<<"#label\t"<<at.x<<'\t'<<at.y<<'\t'<<at.z<<'\t'<<pose.yaw<<'\t'<<grade
                         <<'\t'<<face<<'\t'<<size<<'\t'<<limit<<'\t'<<code<<'\t'<<words<<'\n';
            };
            const auto board=[&](int face,double z)
            {
                return Hall::mount(pose,face*Hall::TypeX,Hall::Side+face*(Hall::TextFace-Hall::Side),z);
            };
            text(Names[i],board(1,Hall::Title),1,0.,35.,Hall::TypeWidth);
            text(destination+"   /   "+notice,board(1,Hall::Detail),1,0.,20.,Hall::TypeWidth,0x5df4cf);
            text("Ausgang / Exit",board(-1,Hall::Title),-1,0.,32.,Hall::TypeWidth);
            text(std::string(Names[i])+"    "+std::to_string(Hall::elevation(pose))+" m",
                 board(-1,Hall::Detail),-1,0.,20.,Hall::TypeWidth);
            text("R48    "+destination,top(Stops::platformCentre(i),Stops::FaceY,Stops::NameZ),-1,pose.pitch,19.,268.);
            text(notice,top(Stops::platformCentre(i),Stops::FaceY,Stops::ClockZ),-1,pose.pitch,17.,268.,0x5df4cf);
            for(int sign:{-1,1})
            {
                text(Names[i],pose.platform(sign*1690.,611.5,263.),1,pose.pitch,23.,174.);
                text(Names[i],pose.platform(sign*1690.,600.,263.),-1,pose.pitch,23.,230.);
                text(sign>0?"A":"B",top(sign*Stops::Door/std::cos(pose.pitch/DegPerRad),
                                      Stops::LetterY,1.05),0,pose.pitch,43.,55.);
            }
        }
        return 0;
    }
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
