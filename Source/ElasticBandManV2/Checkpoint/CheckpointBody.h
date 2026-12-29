#pragma once
#include "CoreMinimal.h"

// Original clockwork patrol. Dimensions in centimetres, forward +X.
// Each piece is rigidly parented to a moving joint. Combine by surface.
namespace EBMGate
{
enum class ERole:uint8 { Patrol,Runner,Warden };
enum class EForm:uint8 { Box,Tube,Orb,Count };
enum class EPaint:uint8 { Ink,Metal,Shell,Trim,Porcelain,Lens,Signal,Count };
enum EJoint:int32 {Hull,Dome,Turret,LeftFan,RightFan,ForeL,ForeR,PadL,PadR,Lid,Total};
struct FPiece
{
    int32 Joint;
    EForm Shape;
    EPaint Paint;
    FTransform Local;
};

inline FLinearColor Pigment(EPaint Id,ERole Role)
{
    switch(Id)
    {
        case EPaint::Ink:return {.012f,.022f,.052f};
        case EPaint::Metal:return {.095f,.175f,.27f};
        case EPaint::Trim:return {.92f,.51f,.065f};
        case EPaint::Porcelain:return {.88f,.91f,.83f};
        case EPaint::Lens:return {.055f,1.85f,2.9f};
        case EPaint::Signal:return {2.8f,.47f,.035f};
        default:return Role==ERole::Patrol?FLinearColor(.64f,.049f,.038f):
                       Role==ERole::Runner?FLinearColor(.03f,.42f,.35f):FLinearColor(.24f,.13f,.48f);
    }
}

inline void Design(TArray<FPiece>& Pieces,ERole Role)
{
    using C=EPaint;
    auto Add=[&](int32 J,EForm Form,C Colour,FVector At,FVector Size,FRotator Rot=FRotator::ZeroRotator)
    {
        Pieces.Add(FPiece{J,Form,Colour,FTransform(Rot,At,Size*.01)});
    };
    auto Tube=[&](int32 J,C Colour,FVector At,double D,double H,FRotator Axis=FRotator::ZeroRotator)
    {
        Add(J,EForm::Tube,Colour,At,FVector(D,D,H),Axis);
    };
    const FRotator Face(90.,0.,0.),Axle(0.,0.,90.);
    // Enamel pillar-box body, fluted brass housing and a levitation bell.
    Tube(Hull,C::Ink,{0,0,-19},59,54);
    Tube(Hull,C::Shell,{0,0,-15},63,44);
    Tube(Hull,C::Metal,{0,0,9},67,8);
    Tube(Hull,C::Trim,{0,0,12},68,2);
    Tube(Hull,C::Ink,{0,0,-40},67,7);
    Tube(Hull,C::Trim,{0,0,-43},65,2);
    Tube(Hull,C::Metal,{0,0,-48},52,9);
    Tube(Hull,C::Lens,{0,0,-53},43,3);
    Tube(Hull,C::Ink,{0,0,-57},37,5);
    Tube(Hull,C::Lens,{0,0,-60},25,2);
    for(int32 I=0;I<16;++I)
    {
        const double A=I*22.5;
        const FRotator R(0.,A,0.);
        Add(Hull,EForm::Box,C::Ink,R.RotateVector({31.,0,-30.}),{3.,5.,8.},R);
        Add(Hull,EForm::Orb,C::Metal,R.RotateVector({33.4,0,8}),{2.6,2.6,2.6});
    }
    // Front badge, reverse access hatch and a recognisable double chevron.
    Tube(Hull,C::Ink,{31,0,-9},27,5,Face);
    Tube(Hull,C::Trim,{34,0,-9},24,2.2,Face);
    Tube(Hull,C::Ink,{36,0,-9},19,2,Face);
    Add(Hull,EForm::Box,C::Metal,{-31,0,-10},{5,28,28});
    for(int32 I=0;I<3;++I) Add(Hull,EForm::Box,C::Ink,{-34,0,-18.+I*7.},{2,22,3});
    for(int32 S:{-1,1})
    {
        Add(Hull,EForm::Box,C::Porcelain,{37.6,S*3.5,-9.},{1.5,8,3},FRotator(0,0,S*32.));
        Add(Hull,EForm::Box,C::Trim,{37.6,S*3.5,-13.},{1.5,8,2},FRotator(0,0,S*32.));
    }

    // Visor and recessed camera with a mechanically sliding rain shutter.
    Tube(Dome,C::Ink,{0,0,-15},43,12);
    Add(Dome,EForm::Orb,C::Shell,{0,0,3},{65,72,50});
    Add(Dome,EForm::Orb,C::Ink,{19,0,1},{37,66,35});
    Tube(Dome,C::Metal,{35,0,1},31,9,Face);
    Tube(Dome,C::Trim,{40,0,1},28,3,Face);
    Tube(Dome,C::Ink,{42,0,1},23,3,Face);
    Tube(Dome,C::Lens,{44,0,1},17,2,Face);
    Tube(Dome,C::Ink,{45.5,0,1},9,1.4,Face);
    Add(Dome,EForm::Orb,C::Porcelain,{46,-3,5},{2,4,4});
    Add(Lid,EForm::Box,C::Ink,{0,0,0},{3,25,10});
    Add(Lid,EForm::Box,C::Trim,{1,0,-5},{2,26,2});
    Add(Dome,EForm::Box,C::Shell,{22,0,20},{33,56,4},FRotator(-6,0,0));
    for(int32 S:{-1,1})
    {
        Tube(Dome,C::Metal,{0,S*34.,3},23,10,Axle);
        Tube(Dome,C::Porcelain,{0,S*39.,3},17,3,Axle);
        Tube(Dome,C::Ink,{0,S*41.,3},8,2,Axle);
        Add(Dome,EForm::Orb,C::Lens,{25,S*24.,1},{6,6,6});
    }
    Tube(Dome,C::Metal,{-4,0,26},24,4);
    Tube(Turret,C::Ink,{0,0,0},18,4);
    Tube(Turret,C::Signal,{0,0,5},13,8);
    Add(Turret,EForm::Box,C::Ink,{-4,0,5},{8,14,9});
    Tube(Turret,C::Metal,{0,0,10},16,2);

    for(int32 S:{-1,1})
    {
        const int32 Fan=S<0?LeftFan:RightFan, Arm=S<0?ForeL:ForeR, Palm=S<0?PadL:PadR;
        // Paired ducted spinners. Leave the fins and hubs distinct.
        Add(Hull,EForm::Box,C::Metal,{-10,S*31.,-24},{18,33,8});
        Tube(Hull,C::Ink,{-11,S*46.,-24},31,23);
        Tube(Hull,C::Shell,{-11,S*46.,-23},33,15);
        Tube(Hull,C::Trim,{-11,S*46.,-15},35,3);
        Tube(Hull,C::Lens,{-11,S*46.,-36},22,3);
        Tube(Fan,C::Ink,{0,0,0},9,5);
        for(int32 I=0;I<3;++I)
        {
            const FRotator R(0,I*120.,0.);
            Add(Fan,EForm::Box,C::Porcelain,R.RotateVector({8.,0,0}),{12,5,2},R);
        }
        // Telescoping spring arms and padded round stops.
        Add(Hull,EForm::Orb,C::Metal,{15,S*31.,-4},{20,20,20});
        Tube(Arm,C::Metal,{.5,0,0},10,1.,Face);
        for(int32 K=1;K<6;++K) Tube(Arm,C::Trim,{K/6.,0,0},14,.042,Face);
        Tube(Palm,C::Ink,{0,0,0},23,14,Face);
        Tube(Palm,C::Porcelain,{5,0,0},25,4,Face);
        Add(Palm,EForm::Orb,C::Shell,{11,0,0},{19,24,24});
        if(Role==ERole::Warden)
        {
            Add(Palm,EForm::Box,C::Metal,{8,0,0},{8,31,44});
            for(int32 K:{-1,1}) Add(Palm,EForm::Box,C::Trim,{13,0,K*18.},{3,30,3});
        }
        if(Role==ERole::Runner)
        {
            Add(Hull,EForm::Box,C::Trim,{-26,S*24.,-3},{48,4,10},FRotator(-28.,-S*24.,0.));
            Tube(Hull,C::Lens,{-20,S*46.,-24},12,26,Face);
        }
    }
}
}

