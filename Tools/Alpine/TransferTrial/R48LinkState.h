#pragma once

#include "R48Pedestrian.h"
#include "AlpineRun.h"

// Two separate loaded levels in one disposable process. Only the endpoint
// and trial purse persist. No actor, ticket, transform or save slot crosses.
namespace R48Transfer
{
enum class Phase { New, Village, ToRail, Platform, ToVillage };
enum class Gate { Neither, Hire, Outside };
constexpr const char* name(Gate Place)
{
    return Place==Gate::Hire?"hire":Place==Gate::Outside?"outside":"none";
}

struct Session
{
    Phase Stage=Phase::New;
    Gate From=Gate::Neither;
    int Wallet=12,Returns=0;
    static constexpr bool validBalance(int Cash) {return Cash>=0 && Cash<=12 && Cash%EBMAlpine::Service::Ticket==0;}

    bool land(Gate Where,bool Standing)
    {
        if(!Standing || Where==Gate::Neither || !validBalance(Wallet))return false;
        if(Stage==Phase::ToVillage && Where==From)++Returns;
        else if(Stage!=Phase::New || Where!=Gate::Hire)return false;
        Stage=Phase::Village;
        return true;
    }

    bool transfer(Gate Where,bool Standing)
    {
        if(Stage!=Phase::Village || (Where!=Gate::Hire && Where!=Gate::Outside) ||
            !Standing || !validBalance(Wallet))return false;
        From=Where;
        Stage=Phase::ToRail;
        return true;
    }

    bool arrive(int& Cash)
    {
        if(Stage!=Phase::ToRail || !validBalance(Wallet) || From==Gate::Neither)return false;
        Cash=Wallet;
        Stage=Phase::Platform;
        return true;
    }

    static constexpr bool affordable(int Destination,int Cash)
    {
        return Destination>=0 && Destination<EBMAlpine::NumStations && validBalance(Cash) &&
            Cash>=(Destination==0?1:2)*EBMAlpine::Service::Ticket;
    }

    bool back(int Platform,bool Occupied,bool Standing,int Cash)
    {
        if(Stage!=Phase::Platform || Platform!=0 || Occupied || !Standing ||
            !validBalance(Cash) || Cash>Wallet || From==Gate::Neither)return false;
        Wallet=Cash;
        Stage=Phase::ToVillage;
        return true;
    }
};

using Point=R48Walk::Point;
using Route=R48Walk::Guide;
inline Gate location(const Route& Q,Point Foot)
{
    if(!Q.Ready || !Route::finite(Foot))return Gate::Neither;
    for(int index:{0,Q.Count-1})
    {
        const Point P=Q.Path[index];
        if(Route::flat(Foot,P)<=135. && std::abs(Foot.Z-P.Z)<=45.)
            return index?Gate::Outside:Gate::Hire;
    }
    return Gate::Neither;
}

struct Arrow
{
    Point Aim;
    double Remaining=0.,OffRoute=0.;
    int Target=0;
};

// Follow the actual apron walk around the doorway instead of pointing
// through walls. Off the measured path first direct the player back to it.
inline Arrow next(const Route& Q,Point Foot)
{
    if(!Q.Ready || !Route::finite(Foot))return {};
    int key=0;
    double nearest=1.e9;
    for(int i=0;i<Q.Count;++i)
    {
        const double d=std::hypot(Route::flat(Foot,Q.Path[i]),Foot.Z-Q.Path[i].Z);
        if(d<nearest){key=i;nearest=d;}
    }
    const int sign=Q.Sign>0?1:-1;
    int look=key;
    double left=nearest;
    for(int i=key;i+sign>=0 && i+sign<Q.Count;i+=sign)
    {
        const Point A=Q.Path[i],B=Q.Path[i+sign];
        const double d=std::hypot(Route::flat(A,B),A.Z-B.Z);
        if(left<135.)
        {
            // Never point past a bend when the following path is occluded.
            if(i!=key && look==i)
            {
                const Point C=Q.Path[i-sign];
                if((A.X-C.X)*(B.X-A.X)+(A.Y-C.Y)*(B.Y-A.Y)>0.)look=i+sign;
            }
            else if(i==key)look=i+sign;
        }
        left+=d;
    }
    return {Q.Path[look],left,nearest,look};
}
} // namespace R48Transfer
