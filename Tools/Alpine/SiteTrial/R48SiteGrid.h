#pragma once

// Game-thread probes in centimetres. Keep the geometry separate from Unreal
// so the identical row order and safety checks can be exercised on a desktop.
#include <cmath>

namespace R48Site
{
constexpr double X=4838.,Y=59047.,Z=2196.59148,Step=100.;
constexpr int Half=90,Side=Half*2+1,Count=Side*Side,Origin=Half*Side+Half;
constexpr float Radius=46.f,HalfHeight=96.f;

struct FPoint
{
    double Xcm,Ycm,Zcm;
};

enum class ESurface { Missing, Transit, Ground };
struct FFloor
{
    double Height=0.;
    ESurface Type=ESurface::Missing;
    bool Valid() const
    {
        return Type!=ESurface::Missing && std::isfinite(Height) && std::abs(Height-Z)<=1700.;
    }
};

enum class EControl { NoFloor, WrongHeight, NoContact, Obstructed, Ready };
enum EFlags { Standing=1, Vacant=2, West=4, South=8 };

struct FCell
{
    int Height=0; // hundredths of a centimetre
    int Flags=0;
    double Cm() const {return Height*.01;}
};

struct FGrid
{
    FCell Cells[Count];
    int Row=0,Lines=0,Sweeps=0,Usable=0,Edges=0;
    FFloor Control;
    EControl State=EControl::NoFloor;

    template<class TProbe>
    EControl Begin(TProbe& Probe)
    {
        if (Row || Lines) return State;
        ++Lines;
        Control=Probe.Floor(X,Y,Z+32.,Z-190.);
        if (!Control.Valid()) return State=EControl::NoFloor;
        const double Gap=Z-Control.Height;
        if (Gap<55. || Gap>135.) return State=EControl::WrongHeight;
        ++Sweeps;
        if (!Probe.Contact(X,Y,Control.Height)) return State=EControl::NoContact;
        ++Sweeps;
        if (!Probe.Open({X,Y,Control.Height+106.},{X,Y,Control.Height+112.}))
            return State=EControl::Obstructed;
        return State=EControl::Ready;
    }

    template<class TProbe>
    bool Stable(TProbe& Probe,bool SameLifts) const
    {
        if (!SameLifts || State!=EControl::Ready || Row!=Side || !Cells[Origin].Flags)
            return false;
        const FFloor Check=Probe.Floor(X,Y,Z+32.,Z-190.);
        return Check.Valid() && Check.Type==Control.Type &&
               std::abs(Check.Height-Control.Height)<=.5 && Probe.Contact(X,Y,Check.Height);
    }

    template<class TProbe>
    bool Connect(TProbe& Probe,const FPoint& A,const FPoint& B)
    {
        if (std::abs(A.Zcm-B.Zcm)>Step*.12+1.e-7) return false;
        const double Top=A.Zcm>B.Zcm?A.Zcm:B.Zcm;
        const double Bottom=A.Zcm<B.Zcm?A.Zcm:B.Zcm;
        ++Lines;
        const FFloor Mid=Probe.Floor((A.Xcm+B.Xcm)*.5,(A.Ycm+B.Ycm)*.5,Top+65.,Bottom-85.);
        if (!Mid.Valid() || std::abs(Mid.Height-(A.Zcm+B.Zcm)*.5)>6.) return false;
        ++Sweeps;
        return Probe.Open({A.Xcm,A.Ycm,A.Zcm+108.},{B.Xcm,B.Ycm,B.Zcm+108.});
    }

    template<class TProbe>
    bool ScanRow(TProbe& Probe)
    {
        if (State!=EControl::Ready || Row>=Side) return false;
        const double Py=Y+Step*(Row-Half);
        for (int Col=0; Col<Side; ++Col)
        {
            const int Index=Row*Side+Col;
            const double Px=X+Step*(Col-Half);
            FFloor Hit=Control;
            if (Index!=Origin)
            {
                ++Lines;
                Hit=Probe.Floor(Px,Py,Z+1110.,Z-1650.);
            }
            if (!Hit.Valid()) continue;
            FCell& Cell=Cells[Index];
            const int Rounded=static_cast<int>(std::round(Hit.Height*100.));
            const double Hz=Rounded*.01;
            ++Sweeps;
            if (!Probe.Open({Px,Py,Hz+106.},{Px,Py,Hz+112.})) continue;
            Cell.Height=Rounded;
            Cell.Flags=Standing;
            ++Usable;
            if (Hit.Type==ESurface::Ground)
            {
                ++Sweeps;
                if (Probe.Open({Px,Py,Hz+106.},{Px,Py,Hz+654.})) Cell.Flags|=Vacant;
            }
            // Test each undirected segment once, after both cells
            // have standing clearance. Do not infer a path across a short void.
            const FPoint P{Px,Py,Hz};
            if (Col && Cells[Index-1].Flags &&
                Connect(Probe,P,{Px-Step,Py,Cells[Index-1].Cm()}))
            {
                Cell.Flags|=West;
                ++Edges;
            }
            if (Row && Cells[Index-Side].Flags &&
                Connect(Probe,P,{Px,Py-Step,Cells[Index-Side].Cm()}))
            {
                Cell.Flags|=South;
                ++Edges;
            }
        }
        ++Row;
        return true;
    }
};
}
