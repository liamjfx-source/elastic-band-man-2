#pragma once

#include "AlpineRun.h"

// Six consecutive shots sampled from one paid service. These are cuts,
// not an elapsed-time or performance measurement. Units are seconds or cm.
namespace R48Film
{
constexpr int FPS=24,PerShot=4*FPS;
constexpr double Step=1./FPS;
struct Shot
{
    const char* Name;
    double Time;        // zero is 2.5 s before leaving Zermatt
    int Stop,Camera;
    double Yaw,Pitch;
};
constexpr Shot Plan[]={
    {"Bridge",308.,0,2,20.,6.},
    {"Gallery",615.,1,3,0.,0.},
    {"Passenger",671.,1,1,0.,0.},
    {"Forest",686.5,1,2,-43.,12.},
    {"Ridge",1700.,4,0,21.,9.},
    {"Summit",1978.75,4,2,-126.,16.}
};
constexpr int Count=static_cast<int>(std::size(Plan)),Total=Count*PerShot;
constexpr int view(int i,bool seated,bool signals)
{
    return i==1 && signals ? 5 : i==2 && seated ? 4 : Plan[i].Camera;
}
struct Capture
{
    int ShotIndex=-1,Index=-1;
    double Time=0.,Origin=0.;
    bool Enabled=false;
    bool valid(const EBMAlpine::Service& train) const
    {
        if(ShotIndex<0 || ShotIndex>=Count || Index<0 || Index>=PerShot || !train.ready() ||
           !train.riding() || train.boardedAt()!=0 || train.target()!=5 || !std::isfinite(Time) ||
           !std::isfinite(train.distance()) || train.velocity()<0. ||
           (train.door()>.0001 && std::abs(train.velocity())>.001))return false;
        const auto& item=Plan[ShotIndex];
        if(std::abs(Time-item.Time-Index*Step)>1.e-6)return false;
        if(ShotIndex!=Count-1 || Time<1980.9-1.e-8)
            return train.station()==item.Stop && train.arrivals()==static_cast<unsigned>(item.Stop) &&
                train.velocity()>0. && train.door()==0. && train.way()==1;
        if(train.station()!=5 || train.way()!=-1 || train.velocity()!=0.)return false;
        return Time<1982.5-1.e-8 ? (train.arrivals()==4 && !train.doorsOpen()) :
            (train.arrivals()==5 && train.requestedExit() && train.doorsOpen());
    }
    bool cut(EBMAlpine::Service& train,int shot)
    {
        if(shot<0 || shot>=Count || shot!=ShotIndex+1 || !train.riding() ||
           train.target()!=5 || train.boardedAt()!=0 || Plan[shot].Time<=Time)return false;
        if(!shot)
        {
            if(!train.doorsOpen() || train.remaining()<2.5)return false;
            train.advance(train.remaining()-2.5);
        }
        else if(!valid(train) || Index!=PerShot-1)return false;
        Time=Plan[shot].Time;
        // Include the boundary frame even after accumulated binary rounding.
        train.advance(Time-(shot?Plan[shot-1].Time+(PerShot-1)*Step:0.)+(!shot?1.e-7:0.));
        ShotIndex=shot;
        Index=0;
        Origin=train.distance();
        return valid(train);
    }
    bool next(EBMAlpine::Service& train)
    {
        if(!valid(train) || Index>=PerShot-1)return false;
        const double before=train.distance();
        train.advance(Step);
        ++Index;
        Time=Plan[ShotIndex].Time+Index*Step;
        return train.distance()>=before && train.distance()-before<21.23 && valid(train);
    }
    int number() const {return ShotIndex*PerShot+Index+1;}
};
}
