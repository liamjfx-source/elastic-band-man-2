#pragma once
// Expectations after actual controller dispatch, panel hit testing or one
// explicit timetable advance. Only the isolated, unattended test uses this.
#include "AlpineRun.h"

namespace R48Controls
{
enum class Action {
    KeyRight,PadLeft,DragOff,TileOne,KeyWait,KeyBoard,PadUse,TilePeak,PadWait,PanelBoard,
    KeyView,PadView,KeyHide,PadShow,Depart,KeySkip,KeyUse,KeyCall,PanelCall,PadCall,PanelUse,PadSkip,KeyHome
};
struct Step
{
    Action Input;
    int Platform,Destination,Cash,Calls;
    int Credit=-1,View=0;
    bool Hidden=false;
};

// The £4 QA purse buys exactly one return. Abandon that last trip at
// Rotenboden, re-board, cancel once and resume without a new fare.
inline constexpr Step Steps[]={
    {Action::KeyRight,  0,1,4,0},
    {Action::PadLeft,   0,5,4,0},
    {Action::DragOff,   0,5,4,0},
    {Action::TileOne,   0,1,4,0},
    {Action::KeyWait,   0,1,4,0},
    {Action::KeyBoard, -1,1,2,0},
    {Action::PadUse,    0,5,4,0},
    {Action::KeyRight,  0,1,4,0},
    {Action::TilePeak,  0,5,4,0},
    {Action::PadWait,   0,5,4,0},
    {Action::PanelBoard,-1,5,2,0},
    {Action::KeyView,  -1,5,2,0,-1,1},
    {Action::PadView,  -1,5,2,0,-1,2},
    {Action::KeyHide,  -1,5,2,0,-1,2,true},
    {Action::PadShow,  -1,5,2,0,-1,2},
    {Action::Depart,   -1,5,2,0,-1,2},
    {Action::KeyUse,   -1,5,2,0,-1,2},
    {Action::KeyCall,  -1,5,2,1,-1,2},
    {Action::PanelCall,-1,5,2,2,-1,2},
    {Action::KeySkip,   5,0,2,5},
    {Action::KeyRight,  5,1,2,5},
    {Action::KeyUse,    5,0,2,5},
    {Action::PadWait,   5,0,2,5},
    {Action::PadUse,   -1,0,0,5},
    {Action::PadCall,  -1,0,0,6},
    {Action::PanelUse,  4,0,0,6,4},
    {Action::KeyRight,  4,1,0,6,4},
    {Action::PadUse,    4,0,0,6,4},
    {Action::KeyWait,   4,0,0,6,4},
    {Action::PanelBoard,-1,0,0,6,4},
    {Action::KeyUse,    4,0,0,6,4},
    {Action::KeyBoard, -1,0,0,6,4},
    {Action::PadSkip,   0,4,0,10},
    {Action::KeyUse,    0,4,0,10},
    {Action::KeyHome,   0,4,0,10}
};
constexpr int Count=static_cast<int>(sizeof Steps/sizeof Steps[0]);

inline bool matches(const Step& S,const EBMAlpine::Service& Train,int Platform,int Selected,
                    int Money,int Credit,int View,bool Hidden)
{
    using EBMAlpine::Phase;
    const bool Seated=S.Platform<0;
    if(!Train.ready() || Platform!=S.Platform || Selected!=S.Destination || Money!=S.Cash ||
       Train.arrivals()!=static_cast<unsigned>(S.Calls) || Train.riding()!=Seated ||
       Credit!=S.Credit || View!=S.View || Hidden!=S.Hidden)return false;
    if(Seated && Train.target()!=Selected)return false;
    if(!Seated && Train.station()!=Platform)return false;
    if(S.Input==Action::KeyWait || S.Input==Action::PadWait)return Train.serves(Platform,Selected);
    if(S.Input==Action::Depart || (S.Input==Action::KeyUse && Seated))
        return Train.phase()==Phase::Moving && Train.door()==0. && std::abs(Train.velocity())>0.;
    if(S.Input==Action::KeyCall || S.Input==Action::PanelCall || S.Input==Action::PadCall)
        return Train.doorsOpen() && Train.station()==(S.Calls==6?4:S.Calls) &&
            Train.boardedAt()==(S.Calls==6?5:0) && Train.velocity()==0. && !Train.requestedExit();
    return true;
}

inline bool clockStep(EBMAlpine::Service& Train,Action Input)
{
    if(!Train.doorsOpen() || !Train.riding() || Train.held())return false;
    if(Input==Action::Depart)
        Train.advance(Train.remaining()+EBMAlpine::Schedule::DoorTime+4.);
    else return false;
    return true;
}
}
