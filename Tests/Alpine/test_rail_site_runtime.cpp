// Exercise the same game-world control and row sampler without Unreal or map data.
#include "R48SiteGrid.h"

#include <cassert>
#include <cstdio>
#include <limits>
#include <memory>

namespace
{
using namespace R48Site;

struct FFixture
{
    bool ContactOk=true,OpenOk=true,Void=false;
    double Base=2100.;
    int GroundHits=0,TransitHits=0,TotalSweeps=0;
    FFloor Floor(double Px,double Py,double Top,double Bottom)
    {
        if (Void || Base>Top || Base<Bottom) return {};
        const double Dx=Px-X,Dy=Py-Y;
        // A 10 cm-wide slot invisible to the one-metre standing grid.
        if (std::abs(Dx-1250.)<5.) return {};
        // A step, broken centre on one edge, known path and obstacle.
        double H=Base;
        if (Dx==400. && Dy==0.) H+=13.;
        if (Dx==550. && Dy==0.) H+=6.2;
        if (Dx==700. && Dy==0.) H+=12.;
        if (Dy==0. && Dx>=-200. && Dx<=0.) {++TransitHits;return {H,ESurface::Transit};}
        ++GroundHits;
        return {H,ESurface::Ground};
    }
    bool Open(FPoint A,FPoint B)
    {
        ++TotalSweeps;
        if (!OpenOk || A.Zcm-HalfHeight<=Base) return false;
        if (B.Zcm>Base+450. && A.Xcm<X-3500. && B.Ycm>Y+200.) return false;
        if (B.Xcm==X-400. && B.Ycm==Y) return false;
        if (B.Xcm==X-600. && A.Xcm==X-500. && A.Ycm==Y) return false;
        return true;
    }
    bool Contact(double Px,double Py,double Hz)
    {
        assert(Px==X && Py==Y && Base==Hz);
        ++TotalSweeps;
        return ContactOk;
    }
};

void Rejected(FFixture Probe,EControl Expected)
{
    auto G=std::make_unique<FGrid>();
    assert(!G->ScanRow(Probe) && !G->Stable(Probe,true));
    assert(G->Begin(Probe)==Expected && !G->ScanRow(Probe));
    assert(G->Row==0 && G->Usable==0 && !G->Stable(Probe,true));
}

int Run(int Argc,char** Argv)
{
    FFixture Bad;
    Bad.Void=true;
    Rejected(Bad,EControl::NoFloor);
    Bad={}; Bad.Base=std::numeric_limits<double>::quiet_NaN();
    Rejected(Bad,EControl::NoFloor);
    Bad={}; Bad.Base=Z-32.;
    Rejected(Bad,EControl::WrongHeight);
    Bad={}; Bad.ContactOk=false;
    Rejected(Bad,EControl::NoContact);
    Bad={}; Bad.OpenOk=false;
    Rejected(Bad,EControl::Obstructed);

    FFixture Probe;
    auto G=std::make_unique<FGrid>();
    assert(G->Begin(Probe)==EControl::Ready);
    for (int I=0;I<Side;++I)
    {
        assert(!G->Stable(Probe,true));
        assert(G->ScanRow(Probe));
    }
    assert(!G->ScanRow(Probe) && G->Row==Side && G->Usable==Count-1);
    assert(G->Cells[Origin].Flags==(Standing|West|South));
    assert(G->Cells[Origin-4].Flags==0 && !(G->Cells[Origin-3].Flags & West));
    assert(!(G->Cells[Origin-5].Flags & West));
    assert(!(G->Cells[Origin+4].Flags & West) && !(G->Cells[Origin+6].Flags & West));
    assert(G->Cells[Origin+7].Flags & West);
    assert(!(G->Cells[Origin+Side*4-38].Flags & Vacant));
    assert(G->Cells[Origin+Side*4-34].Flags & Vacant);
    int Edges=0;
    for (int I=0;I<Count;++I)
    {
        const int F=G->Cells[I].Flags;
        if (F&South) {++Edges;assert(I>=Side && G->Cells[I-Side].Flags);}
        if (F&West) {++Edges;assert(I%Side && G->Cells[I-1].Flags);}
        if (I%Side==Half+13) assert(!(F&West));
        if (F&Vacant) assert(F&Standing);
    }
    assert(G->Edges==Edges && G->Sweeps==Probe.TotalSweeps);
    assert(!G->Stable(Probe,false));
    FFixture Changed=Probe;
    Changed.Base+=.51;
    assert(!G->Stable(Changed,true));
    Changed=Probe; Changed.ContactOk=false;
    assert(!G->Stable(Changed,true));
    assert(G->Stable(Probe,true));
    std::printf("Site sampler OK. Cells %d, usable %d, edges %d, floor %d, capsule %d\n",
        Count,G->Usable,G->Edges,G->Lines,G->Sweeps);
    if (Argc==4)
    {
        auto* Out=std::fopen(Argv[1],"wx");
        if (!Out) return 1;
        std::fprintf(Out,"R48R1 %s %s\n",Argv[2],Argv[3]);
        for (int I=0;I<6;++I)
            std::fprintf(Out,"L %d %d %d 2100\n",I,I%2?-25600:-2500,55500+(I/2)*8100);
        for (const auto& P:G->Cells) std::fprintf(Out,"%d %d\n",P.Height,P.Flags);
        std::fprintf(Out,"END %d %d %d %d %d %d %d\n",Count,G->Lines,G->Sweeps,
            G->Usable,G->Edges,Probe.GroundHits,Probe.TransitHits);
        if (std::fclose(Out)) return 1;
    }
    return 0;
}
}

int main(int argc,char** argv) {return Run(argc,argv);}
