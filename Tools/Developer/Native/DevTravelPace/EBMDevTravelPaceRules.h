#pragma once
// Portable developer travel timing; no Unreal or global time dilation.
namespace EBMTravelPaceRules {
inline constexpr int Speeds[]={1,2,5,10};
inline constexpr int Next(int Index){return (Index+1)%4;}
inline constexpr int Rate(int Index){return Speeds[Index];}
inline double PhasedElapsed(double Elapsed,double Wall,double Travel,int Pace){
    // Integrate the two door intervals in real time, transit at selected pace.
    if(Wall<=0.)return Elapsed;
    if(Pace==1)return Elapsed+Wall;
    const double Open=1.6, Close=Travel+Open;
    if(Elapsed<Open){const double Needed=Open-Elapsed;
        if(Wall<=Needed)return Elapsed+Wall;
        Wall-=Needed;Elapsed=Open;}
    if(Elapsed<Close){const double Needed=(Close-Elapsed)/Pace;
        if(Wall<=Needed)return Elapsed+Wall*Pace;
        Wall-=Needed;Elapsed=Close;}
    return Elapsed+Wall;
}
}
