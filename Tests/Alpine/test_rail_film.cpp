#include "RailData.h"
#include "R48Film.h"
#include "R48Lighting.h"
#include <cassert>
#include <cstdio>
#include <string>

int main(int argc,char** argv)
{
    using namespace R48Film;
    using namespace EBMAlpine;
    const bool table=argc==2 && std::string(argv[1])=="--table";
    auto track=EBMRailData::makeLine();
    EBMRailLamps::Lighting tunnel;
    assert(tunnel.fit(track));
    int count=0;
    for(bool fitted:{false,true})for(bool signals:{false,true})
    {
        Capture film;
        Service train;
        int cash=12;
        assert(train.start(track) && !film.cut(train,0) && !film.next(train));
        assert(train.board(0,5,cash,true,true)==Result::Accepted && cash==10);
        assert(!film.cut(train,1) && !film.cut(train,-1));
        int observed=0;
        for(int shot=0;shot<Count;++shot)
        {
            assert(film.cut(train,shot));
            assert(!film.cut(train,shot) && !film.cut(train,shot+1));
            assert(view(shot,fitted,signals)>=0 && view(shot,fitted,signals)<=5);
            const double begin=train.distance();
            for(int j=0;j<PerShot;++j)
            {
                if(j)assert(film.next(train));
                assert(film.number()==++observed && film.valid(train));
                if(shot==1)assert(tunnel.cover(train.distance())>.9);
                if(table && fitted && signals)
                    std::printf("%d,%d,%d,%.6f,%.3f,%.4f,%.6f,%d\n",film.number(),shot+1,train.station(),
                                film.Time,train.distance(),train.velocity(),train.door(),train.way());
            }
            assert(!film.next(train));
            if(!table && fitted && signals)
                std::printf("%s stop %d to %d, start %.2f cm, end %.2f cm\n",
                    Plan[shot].Name,Plan[shot].Stop,train.station(),begin,train.distance());
            ++count;
        }
        assert(observed==Total && train.requestedExit() && train.station()==5 && train.arrivals()==5);
        assert(train.exit(cash,true)==Result::Accepted && cash==10);
        assert(!film.valid(train) && !film.cut(train,Count));
    }
    if(!table)std::printf("Film replay passed %d shots, %d frames, public and fitted, with and without signals.\n",count,count*PerShot);
}
