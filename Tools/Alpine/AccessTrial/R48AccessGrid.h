#pragma once
#include <cmath>

// Local, connected transit sampling only. A chair, floor or road never becomes
// developable land by being reached here. Keep the separate site rules intact.
namespace R48Access
{
constexpr int Half=80,Side=Half*2+1,Total=Side*Side,Origin=Half*Side+Half;
constexpr double X=4838.,Y=59047.,Anchor=2196.59148,Step=25.;
constexpr float Radius=38.f,HalfHeight=90.f;
// Diagnostic movement envelope for testing the actual ramp. This does
// not change the 12% station access constraint in access_site.py.
constexpr int Limit=1500; // hundredths of a cm per 25 cm horizontal step

struct FSupport
{
    double Z=0.;
    bool Valid=false;
};
struct FStep
{
    int Id=0,Parent=-1,Height=0;
    double Z() const {return Height*.01;}
    int I() const {return Id%Side-Half;}
    int J() const {return Id/Side-Half;}
};

struct FSearch
{
    // Store discoveries in FIFO order and preserve their supporting parents.
    // Alternative incoming edges remain available when a trial edge fails.
    bool Seen[Total]{};
    FStep Queue[Total];
    int Size=0,Next=0,Lines=0,Contacts=0,Sweeps=0;
    int Miss=0,Height=0,Midpoint=0,Obstruction=0,MissingSupport=0;
    int Failure[4]{};

    static bool Valid(FSupport H)
    {
        return H.Valid && std::isfinite(H.Z) && std::abs(H.Z-Anchor)<1700.;
    }
    template<class TProbe>
    bool Begin(TProbe& World,double Known)
    {
        if (Size || Lines || !std::isfinite(Known) || Anchor-Known<55. || Anchor-Known>135.) return false;
        ++Lines;
        const FSupport First=World.Floor(X,Y,Anchor+32.,Anchor-190.);
        if (!Valid(First) || std::abs(First.Z-Known)>.51) return false;
        ++Contacts;
        if (!World.Contact(X,Y,First.Z)) return false;
        ++Sweeps;
        if (!World.Open(X,Y,First.Z,X,Y,First.Z)) return false;
        Queue[Size++]={Origin,-1,static_cast<int>(std::round(First.Z*100.))};
        Seen[Origin]=true;
        return true;
    }

    template<class TProbe>
    int Try(TProbe& World,const FStep& A,int Col,int Row,int Parent)
    {
        const double Ax=X+A.I()*Step,Ay=Y+A.J()*Step,Bx=X+Col*Step,By=Y+Row*Step;
        const double Az=A.Z();
        // A short local trace follows the floor through a doorway. The high
        // column cast used to screen a station may see a roof instead.
        ++Lines;
        const FSupport Hit=World.Floor(Bx,By,Az+24.,Az-24.);
        if (!Valid(Hit)) {++Miss;return 1;}
        const int H=static_cast<int>(std::round(Hit.Z*100.));
        if (std::abs(H-A.Height)>Limit) {++Height;return 2;}
        const double Bz=H*.01;
        ++Lines;
        const double Mid=(Az+Bz)*.5;
        const FSupport Between=World.Floor((Ax+Bx)*.5,(Ay+By)*.5,Mid+18.,Mid-18.);
        if (!Valid(Between) || std::abs(Between.Z-Mid)>4.) {++Midpoint;return 3;}
        ++Contacts;
        if (!World.Contact(Bx,By,Bz)) {++MissingSupport;return 4;}
        ++Sweeps;
        if (!World.Open(Ax,Ay,Az,Bx,By,Bz)) {++Obstruction;return 5;}
        const int Id=(Row+Half)*Side+Col+Half;
        Seen[Id]=true;
        Queue[Size++]={Id,Parent,H};
        return 0;
    }

    template<class TProbe>
    bool Advance(TProbe& World,int Budget)
    {
        if (!Size || Budget<=0) return false;
        constexpr int Dx[4]={1,0,-1,0},Dy[4]={0,1,0,-1};
        while (Next<Size && Budget-->0)
        {
            const FStep A=Queue[Next];
            for (int K=0;K<4;++K)
            {
                const int I=A.I()+Dx[K],J=A.J()+Dy[K];
                if (std::abs(I)>Half || std::abs(J)>Half || Seen[(J+Half)*Side+I+Half]) continue;
                const int Reason=Try(World,A,I,J,Next);
                if (!Next) Failure[K]=Reason;
            }
            ++Next;
        }
        return Next==Size;
    }

    template<class TProbe>
    bool Stable(TProbe& World) const
    {
        if (!Size || Next!=Size) return false;
        const FSupport End=World.Floor(X,Y,Anchor+32.,Anchor-190.);
        return Valid(End) && std::abs(End.Z-Queue[0].Z())<=.51 &&
               World.Contact(X,Y,End.Z) && World.Open(X,Y,End.Z,X,Y,End.Z);
    }
};
}
