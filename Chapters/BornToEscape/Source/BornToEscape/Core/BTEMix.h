#pragma once
#include "BTEDirector.h"
namespace bte {
inline constexpr const char* stems[]={"Rain","Crowd","Rotor","Factory","Surf","Engine","Pines"};
inline constexpr const char* effects[]={"None","Chime","Unwind","Pull","Snap","Creak","Brake","Knock","Gong",
    "Slide","Pickup","Fling","Bounce","Crackle","Whirr","Fail","Warning","Hydraulic","Latch","Net","Spark",
    "Splash","Cuff","Step","Wave","Cheer","Page","Hammer","Rustle","Whoosh","Click","Saw","Ember","Land","Bell","Salute"};
static_assert(sizeof(effects)/sizeof(*effects)==index(Sound::Salute)+1);
struct Bed {
    double rain=0,crowd=0,rotor=0,factory=0,surf=0,engine=0,pines=0;
    std::array<double,7> levels()const{return {rain,crowd,rotor,factory,surf,engine,pines};}
};
inline Bed balance(const Play& s){
    if(s.intro()){
        auto f=frame(s.movie);
        if(f.set==Set::Bridge)return {.168,.23,.087,.043,.06};
        if(f.set==Set::Skyline)return {.27,.02,.22,.148};
        if(f.leak)return {.047,0,0,.18};
        return {.064,.059,.02,.117};
    }
    if(s.room()==Room::Island)return {0,0,0,0,.48,0,.42};
    if(s.room()==Room::Crossing){
        auto t=s.clock.travel;
        return {.42*(1.-ramp(t,.15,.491)),.46*(1.-ramp(t,.065,.296)),0,0,
                .22+.26*t,.56*ramp(t,.107,.226)*(1.-ramp(t,.735,.94)),.42*ramp(t,.66,.986)};
    }
    if(s.room()==Room::Bridge){
        auto t=s.clock.crowd;
        if(s.p.waved&&!s.p.offer&&s.clock.wave<15.12)return {.094,.087,0,0,.084};
        return {.47-t*.16,.36+t*.35,(1.-t)*.41,(1.-t)*.112,.21};
    }
    if(s.room()==Room::Pursuit){
        if(streetShelter(s.pos)&&s.p.cover)return {.089,.042,.034,.13};
        return {.57,.22*clamp(s.pos.x/43.),.47,.42,.21};
    }
    if(s.room()==Room::Training)return {0,0,0,.119};
    if(s.room()==Room::Collector){
        double u=s.pose.motion==Motion::Giant?ramp(s.pos.z,3.,8.73):0.;
        return {blend(.19,.57,u),.045*(1.-u),blend(.131,.47,u),
                blend(s.p.boss.phase==Boss::Down?.193:.61,.42,u),.21*u};
    }
    if(s.onTape())return {.042,.0,.012,.091};
    if(s.p.radio)return {.044,0,.01,.134};
    return {.127,.032,.041,.367};
}
inline bool offering(const Play& s){
    return s.room()==Room::Bridge&&s.p.waved&&!s.p.offer&&s.clock.wave<15.12;
}
}
