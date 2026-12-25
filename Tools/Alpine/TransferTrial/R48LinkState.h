#pragma once

#include "R48Pedestrian.h"
#include "AlpineRun.h"
#include <algorithm>

// Two separate levels in one disposable process. Only value data crosses.
// No actor, live ticket, transform or save slot leaves the loaded level.
namespace R48Transfer
{
enum class Phase { New, Village, ToRail, Platform, ToVillage };
enum class Gate { Neither, Hire, Outside };
constexpr const char* name(Gate Place)
{
    return Place==Gate::Hire?"hire":Place==Gate::Outside?"outside":"none";
}

// Store only the controls that were actually painted on the village HUD.
// The atlas consumes its own input. A tap cannot survive a gate change,
// a hidden panel, an interrupted pointer or a change in viewport size.
enum class Button { None, Transfer, Map };
struct Card
{
    struct Box
    {
        double X,Y,W,H;
        bool contains(double x,double y) const {return x>X && x<X+W && y>Y && y<Y+H;}
    };
    static constexpr double Margin=14.,Width=356.,Height=188.;
    static constexpr Box Ride{14.,102.,327.,44.},Atlas{259.,5.,82.,40.};
    int PixelsX=0,PixelsY=0;
    Gate Where=Gate::Neither;
    bool Map=false;
    double scale() const
    {
        if(PixelsX<240 || PixelsY<180)return 0.;
        const double ui=std::clamp(std::min(PixelsX/825.,PixelsY/555.),1.,1.45);
        return std::min({ui,PixelsX/(Width+2.*Margin),PixelsY/(Height+2.*Margin)});
    }
    Button hit(double x,double y) const
    {
        const double u=scale();
        if(u<=0. || !std::isfinite(x) || !std::isfinite(y))return Button::None;
        const double left=x/u-Margin,top=y/u-Margin;
        if(Map && Atlas.contains(left,top))return Button::Map;
        if((Where==Gate::Hire || Where==Gate::Outside) && Ride.contains(left,top))return Button::Transfer;
        return Button::None;
    }
    bool same(const Card& b) const
    {
        return PixelsX==b.PixelsX && PixelsY==b.PixelsY && Where==b.Where && Map==b.Map;
    }
};

struct Tap
{
    Card Shown{};
    Button Held=Button::None;
    bool Neutral=false,Finger=false;
    double Painted=-1.,Since=0.,X=0.,Y=0.;
    void cancel(){Neutral=false;Held=Button::None;}
    void hide(){*this=Tap{};}
    void draw(Card now,double time)
    {
        if(!now.same(Shown) || time<Painted || time-Painted>.50)cancel();
        if(!std::isfinite(time) || now.scale()<=0.)return hide();
        Shown=now;
        Painted=time;
    }
    struct Sample
    {
        double x,y,seconds;
        bool touch,start,down,end;
    };
    Button read(Card actual,Sample p)
    {
        const auto Abandon=[this](){cancel();return Button::None;};
        if(!actual.same(Shown) || Painted<0. || !std::isfinite(p.seconds) ||
           p.seconds<Painted || p.seconds-Painted>.50)return Abandon();
        if(!p.start && !p.down && !p.end)
        {
            cancel();
            Neutral=true;
            return Button::None;
        }
        const auto over=Shown.hit(p.x,p.y);
        if(over==Button::None)return Abandon();
        if(p.start)
        {
            if(!Neutral || Held!=Button::None || (!p.down && !p.end))return Abandon();
            Neutral=false;
            X=p.x;Y=p.y;
            Finger=p.touch;
            Held=over;
            Since=p.seconds;
        }
        if(Held!=over || Finger!=p.touch || p.seconds<Since || p.seconds-Since>1.5 ||
           std::hypot(p.x-X,p.y-Y)>(Finger?13.:7.)*Shown.scale())return Abandon();
        if(!p.end)return Button::None;
        cancel();
        return over;
    }
};

// Game-thread startup, possession and support are different events. Shader
// or skinned-mesh compilation during SpawnActor cannot consume a landing
// timeout before the first post-possession movement tick has happened.
enum class Support { Waiting, Grounded, Failed };
struct Landing
{
    double Began=-1.,Active=0.,Last=-1.;
    int Samples=0,Settled=0;
    static constexpr double StartupLimit=240.;
    static constexpr double ActiveLimit=15.,WallLimit=150.;
    void begin(double now)
    {
        *this=Landing{};
        Began=Last=now;
    }
    Support sample(double now,double dt,bool solid,double speed,bool atGate)
    {
        if(!std::isfinite(Began) || !std::isfinite(now) || !std::isfinite(dt) ||
           !std::isfinite(speed) || speed<0. || Began<0. || now<Last || dt<0.)
            return Support::Failed;
        if(now-Began>WallLimit || Active>=ActiveLimit)return Support::Failed;
        if(dt==0.)return Support::Waiting;
        Last=now;
        Active+=std::min(dt,.25);
        ++Samples;
        if(solid && speed<=2. && atGate)++Settled;
        else Settled=0;
        return Settled>=5 ? Support::Grounded : Support::Waiting;
    }
};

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

    // Only an unoccupied service can leave the loaded railway. Advance
    // using playable village time. Loads, initial placement and pauses
    // cannot consume the remaining door time or add phantom stops.
    EBMAlpine::Service AwayTrain;
    bool Compact=false;
    double AwaySeconds=0.;

    bool arrive(int& Cash,EBMAlpine::Service& Train,bool& Small)
    {
        if(Stage!=Phase::ToRail || !validBalance(Wallet) || From==Gate::Neither ||
           !Train.ready() || Train.riding() || AwayTrain.riding() ||
           (Returns>0)!=AwayTrain.ready())return false;
        if(AwayTrain.ready())Train=AwayTrain;
        AwayTrain=EBMAlpine::Service{};
        Cash=Wallet;
        Small=Compact;
        Stage=Phase::Platform;
        return true;
    }

    bool back(int Platform,bool Occupied,bool Standing,int Cash,
              const EBMAlpine::Service& Train,bool Small)
    {
        if(Stage!=Phase::Platform || Platform!=0 || Occupied || !Standing ||
           !Train.ready() || Train.riding() || AwayTrain.ready() ||
           !validBalance(Cash) || Cash>Wallet || From==Gate::Neither)return false;
        Wallet=Cash;
        Compact=Small;
        AwayTrain=Train;
        // Neither the passenger nor a previous overlap survives unloading.
        AwayTrain.threshold(false);
        AwaySeconds=0.;
        Stage=Phase::ToVillage;
        return true;
    }

    void advance(double Seconds)
    {
        if(Stage!=Phase::Village || !AwayTrain.ready() || !std::isfinite(Seconds) ||
           Seconds<=0. || Seconds>86400.)return;
        AwayTrain.advance(Seconds);
        AwaySeconds+=Seconds;
    }

    struct Departure
    {
        double Opens=-1.,Closes=-1.;
        bool boarding() const {return Opens==0. && Closes>0.;}
    };

    Departure departure()const
    {
        if(Stage!=Phase::Village)return {};
        if(!AwayTrain.ready())return {0.,EBMAlpine::Schedule::Turn};
        auto Preview=AwayTrain;
        double Time=0.;
        for(int i=0;i<=8*EBMAlpine::NumStations;++i)
        {
            if(Preview.held())return {};
            if(Preview.serves(0,1))return {Time,Time+Preview.remaining()};
            const double Step=std::max(1.e-8,Preview.remaining());
            Preview.advance(Step);
            Time+=Step;
        }
        return {};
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
