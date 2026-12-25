#include "R48AccessGrid.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>

namespace
{
using namespace R48Access;

struct FFixture
{
    bool Sealed=false,Steep=false,Loaded=true;
    int Floors=0,Contacts=0,Sweeps=0;
    FSupport Floor(double Px,double Py,double Top,double Bottom)
    {
        ++Floors;
        if (!Loaded) return {};
        const double East=Px-X,North=Y-Py;
        // An opaque roof blocks the high station trace. The approach is a
        // narrow bent path under the roof, then a flat yard beyond 2 m.
        if (Top>2500. && North<200.) return {};
        if (North<0. || (North<200. && std::abs(East)>25.) || East>1400.) return {};
        if (North==312.5) return {}; // incomplete support between two centres
        const double Z=2100.-(Steep?(North>200.?200.:North)*.38365:0.);
        return {Z,Z>=Bottom && Z<=Top};
    }
    bool Contact(double Px,double,double) {++Contacts;return Px>X-800.;}
    bool Open(double Ax,double Ay,double,double Bx,double By,double)
    {
        ++Sweeps;
        if (Sealed && (Ax!=Bx || Ay!=By)) return false;
        if (By==Y-75. && Bx==X) return false; // chair in the direct path
        return Bx<X+925.;
    }
};

void verify(FFixture Probe,const char* File,const char* Run,const char* Prior,const char* Hash)
{
    auto G=std::make_unique<FSearch>();
    assert(!G->Stable(Probe) && !G->Advance(Probe,100));
    assert(G->Begin(Probe,2100.) && !G->Begin(Probe,2100.));
    int passes=0;
    while (!G->Advance(Probe,19)) assert(++passes<Total);
    assert(G->Next==G->Size && Probe.Floors==G->Lines && Probe.Sweeps==G->Sweeps &&
           Probe.Contacts==G->Contacts && G->Stable(Probe));
    assert(G->Failure[0]==(Probe.Sealed?5:0));
    assert(G->Failure[1]==1 && G->Failure[3]==(Probe.Sealed?5:0));
    if (Probe.Sealed) {assert(G->Size==1);return;}
    assert(G->Size>250 && G->Midpoint && G->MissingSupport && G->Obstruction);
    assert(G->Seen[Origin-8*Side] && !G->Seen[Origin-3*Side] && !G->Seen[Origin-13*Side]);
    for (int I=1;I<G->Size;++I)
    {
        const auto& Point=G->Queue[I];
        assert(Point.Parent>=0 && Point.Parent<I && Point.I()>-32 && Point.I()<37);
        const auto& Parent=G->Queue[Point.Parent];
        assert(std::abs(Parent.Height-Point.Height)<=Limit);
        assert(std::abs(Parent.I()-Point.I())+std::abs(Parent.J()-Point.J())==1);
        if (Point.Id==Origin-8*Side)
            assert(Point.Height==(Probe.Steep?202327:210000));
    }
    Probe.Loaded=false;
    assert(!G->Stable(Probe));
    if (!File) return;
    auto* Out=std::fopen(File,"wx");
    assert(Out);
    std::fprintf(Out,"R48A1 %s %s %s\n",Run,Prior,Hash);
    for (int I=0;I<6;++I)
        std::fprintf(Out,"L %d %d %d 2100\n",I,I%2?-25600:-2500,55500+(I/2)*8100);
    for (int I=0;I<G->Size;++I)
    {
        const auto& Node=G->Queue[I];
        std::fprintf(Out,"%d %d %d %d\n",Node.I(),Node.J(),Node.Height,Node.Parent);
    }
    std::fprintf(Out,"END %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
        G->Size,G->Lines,G->Contacts,G->Sweeps,G->Miss,G->Height,G->Midpoint,G->MissingSupport,
        G->Obstruction,G->Failure[0],G->Failure[1],G->Failure[2],G->Failure[3]);
    assert(std::fclose(Out)==0);
}
}

int main(int argc,char** argv)
{
    FFixture Q;
    assert(!std::make_unique<FSearch>()->Begin(Q,std::numeric_limits<double>::quiet_NaN()));
    assert(!std::make_unique<FSearch>()->Begin(Q,2110.));
    assert(!std::make_unique<FSearch>()->Begin(Q,1000.));
    verify(FFixture{true},nullptr,nullptr,nullptr,nullptr);
    const bool Save=argc==6;
    verify(FFixture{},Save?argv[1]:nullptr,Save?argv[3]:nullptr,Save?argv[4]:nullptr,Save?argv[5]:nullptr);
    verify(FFixture{false,true},Save?argv[2]:nullptr,Save?argv[3]:nullptr,Save?argv[4]:nullptr,Save?argv[5]:nullptr);
    std::puts("R48 dense access passed blocked, flat detour and 76.73 cm descent probes.");
}
