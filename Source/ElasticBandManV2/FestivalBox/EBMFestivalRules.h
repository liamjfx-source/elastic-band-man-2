#pragma once
#include "EBMFestivalBox.h"
#include "../EBMWorld.h"
#include "../Storybook/EBMStorybook.h"

namespace EBMFeast
{
using EBMBook::EStation;
constexpr const TCHAR* Domain=TEXT("festival");
enum EModel : int32
{
    Bee, Sun, Leaf, MoonLamp, LeafLamp, StarLamp, LittleFir, SpringBasket,
    Jack, StarFir, Total
};
constexpr const TCHAR* Asset[Total]={
    TEXT("Bee"),TEXT("Sun"),TEXT("Leaf"),TEXT("MoonLamp"),TEXT("LeafLamp"),TEXT("StarLamp"),
    TEXT("LittleFir"),TEXT("SpringBasket"),TEXT("Jack"),TEXT("StarFir")
};
constexpr EStation Where[Total]={
    EStation::Mill,EStation::Shop,EStation::Clinic,
    EStation::Shop,EStation::Mill,EStation::Bench,EStation::Tent,
    EStation::Tent,EStation::Tent,EStation::Tent
};
constexpr const TCHAR* Titles[]={TEXT(""),TEXT("Easter   /   Three tiny gardens"),
    TEXT("Halloween   /   The lantern code"),TEXT("Christmas   /   One star short")};
constexpr const TCHAR* Keys[]={TEXT(""),TEXT("eggs"),TEXT("lamps"),TEXT("fir")};
constexpr int32 End[]={0,7,3,7};
constexpr int32 Pay=10;
constexpr int32 Lanterns[]={MoonLamp,StarLamp,LeafLamp};
constexpr const TCHAR* Signs[]={TEXT("Moon"),TEXT("Leaf"),TEXT("Star")};
constexpr const TCHAR* Eggs[]={TEXT("Bumblebee"),TEXT("Sunrise"),TEXT("Green leaf")};

inline int32 Number(const FString& Topic)
{
    for(int I=1;I<=3;++I) if(Topic==Keys[I]) return I;
    return 0;
}
inline int32 Featured(const FDateTime& Date)
{
    const int Month=Date.GetMonth();
    if(Month==12 || (Month==1 && Date.GetDay()<=6)) return 3;
    if(Month==10) return 2;
    if(Month==3 || Month==4) return 1;
    return 0;
}

template<typename T>
inline int32 Read(const T& State,const TCHAR* Key)
{
    return int32(State.Get(Domain,Key));
}
template<typename T>
inline bool Earned(const T& State,int32 I)
{
    return I>=1 && I<=3 && (Read(State,TEXT("won"))&(1<<(I-1)));
}

inline bool Needed(const UEBMJourney& State,int32 Model)
{
    if(Model<0 || Model>=Total) return false;
    const int32 Active=Read(State,TEXT("active"));
    if(Active<0 || Active>3) return false;
    if(!Active) return Model>=SpringBasket && Read(State,TEXT("show"))==Model-SpringBasket+1;
    const int32 Score=Read(State,Keys[Active]);
    if(Score<0 || Score>End[Active]) return false;
    if(Active==1) return Model<=Leaf && !(Score&(1<<Model));
    if(Active==2)
    {
        for(int32 I=Score;I<3;++I) if(Model==Lanterns[I]) return true;
        return false;
    }
    return Active==3 && Model==LittleFir;
}

inline bool Near(AEBMCharacter& H,int32 Model)
{
    auto* C=H.FindComponentByClass<UEBMFestivalBox>();
    auto* A=C?C->Prop(Model):nullptr;
    return A && EBMBook::Beside(H,*A,215.);
}
}

