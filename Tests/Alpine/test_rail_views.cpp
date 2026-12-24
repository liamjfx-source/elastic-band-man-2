#include "R48ViewTour.h"
#include "R48Lighting.h"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

static void require(bool ok,const char* step)
{
    if (!ok) {std::fprintf(stderr,"Views failed: %s\n",step);std::exit(1);}
}

int main()
{
    using namespace EBMRailViews;
    using namespace EBMAlpine;
    const auto line=EBMRailData::makeLine();
    EBMRailLamps::Lighting lights;
    require(lights.fit(line),"route");
    for (bool coil:{false,true})
    {
        Service train;
        int cash=12;
        require(train.start(line) && !advance(train,1),"empty platform");
        require(train.waitFor(0,5,true)==Result::Accepted &&
                train.board(0,5,cash,true,true)==Result::Accepted,"standard ticket");
        require(!advance(train,0) && !advance(train,Count) && !advance(train,6),"order guard");
        std::set<std::string> captures;
        std::set<int> stops;
        for (int i=0;i<Count;++i)
        {
            const Shot& shot=Sequence[i];
            captures.insert(shot.name);
            stops.insert(shot.station);
            if (i==0) continue;
            require(advance(train,i),shot.name);
            const int view=camera(i,coil);
            require(view>=-1 && view<=(coil?4:3),"view index");
            require((view==4)==(i==2 && coil),"character framing");
            for(int bay=0;bay<EBMRailLamps::Count;++bay)
                require(lights.cover(train.distance()+EBMRailLamps::along(bay))==(i==4?1.:0.),
                        "wrong daylight or tunnel");
            if (i==8) require(std::abs(train.distance()-802391.483)<.01,"replay frame 560");
            if (i==4 || i==8) require(!advance(train,i),"moving frame repeated");
            if (!coil) std::printf("%s stop=%d view=%d offset_m=%.1f\n",shot.name,
                                   train.station(),view,train.distance()*.01);
        }
        require(captures.size()==Count && stops.size()==6 && train.requestedExit() &&
                train.arrivals()==5 && train.way()==-1,"itinerary");
        require(train.exit(cash,true)==Result::Accepted && cash==10 && !train.riding(),"alight");
    }
    std::puts("Views route passed with and without character. No engine imagery tested.");
}
