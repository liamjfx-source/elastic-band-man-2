#pragma once
#include "BTEMount.h"
#include "../Core/BTEEncounters.h"
namespace bte::art::cast {
// Local -X is the chest direction. These performances belong exclusively to
// the human cast. There is no player mesh, head or likeness in the foundry.
enum class Role { Correspondent, Technician, Voss, Arthur, Steersman, Neighbour, Officer };
struct Look {
    Role role;
    Ink coat,trim,skin,hair;
    int id;
};
inline constexpr Ink salt{0xada899,Finish::Cloth}, navy{0x13273a,Finish::Cloth},
    umber{0x492a23,Finish::Cloth},oil{0xf39d21,Finish::Lacquer}, fair{0xde9979,Finish::Skin},
    terra{0xc57c5d,Finish::Skin},beech{0x925038,Finish::Skin};
inline constexpr Look reporter{Role::Correspondent,{0x19314b,Finish::Lacquer},navy,fair,umber,1};
inline constexpr Look scientist{Role::Voss,{0xc8cfbb,Finish::Cloth},teal,fair,salt,2};
inline constexpr Look technician{Role::Technician,{0x2c766e,Finish::Cloth},cream,terra,umber,3};
inline constexpr Look fisherman{Role::Arthur,oil,navy,terra,salt,4};
inline constexpr Look helm{Role::Steersman,oil,navy,terra,salt,5};
struct Manner {
    // All six end effectors in figure-local metres.
    V wrist[2]={{-.18,-.288,.87},{-.18,.288,.87}};
    V feet[2]={{.04,-.145,.095},{-.108,.14,.095}};
    double palm[2]={0,0},wave[2]={0,0};
    double nod=0,turn=0,tilt=0,jaw=0,blink=0,stoop=0,drop=0;
    V shift{};
    bool lean=false;
};
using Performance=std::function<Manner(const Cue&)>;
void perform(Mill& m,Look look,Transform stage,Performance play);
void ensemble(Mill& m,int id,int lod,double gesture,bool police=false);
void signal(Mill& m,V base,double height,bool lens);
void weathercoat(Mill& m,const Look& look);
void cutaway(Mill& m,Look look);
void microphone(Mill& m,V p);
void makeBeard(Mill& m,Ink hair);
void raise(Manner& pose,int hand,double weight,double wave);
void arthur(Mill& m,bool studio);
void presenter(Mill& m);
void navigator(Mill& m,Transform base);
}
