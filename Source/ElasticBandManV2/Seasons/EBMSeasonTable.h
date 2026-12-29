#pragma once

#include "CoreMinimal.h"

namespace EBMSeasons
{
enum class ETime : uint8 { Spring, Summer, Autumn, Winter };

inline ETime Season(const FDateTime& Day)
{
    const int32 M=Day.GetMonth();
    if(M<3 || M==12) return ETime::Winter;
    return M<6?ETime::Spring:M<9?ETime::Summer:ETime::Autumn;
}

inline const TCHAR* Name(ETime S)
{
    switch(S)
    {
    case ETime::Spring:return TEXT("Spring");
    case ETime::Summer:return TEXT("Summer");
    case ETime::Autumn:return TEXT("Autumn");
    default:return TEXT("Winter");
    }
}

// Reproducible daily forecast. The same daylight hour always gives the
// same local conditions for this UTC date. No changes to global game RNG.
inline uint32 Mix(uint32 N)
{
    N^=N>>16;
    N*=0x7feb352du;
    N^=N>>15;
    N*=0x846ca68bu;
    return N^(N>>16);
}

struct FSky
{
    ETime Season=ETime::Summer;
    double Rain=0.,Snow=0.,Wind=0.,Bearing=0.;
    int32 Slot=0;
    const TCHAR* Outlook() const
    {
        if(Snow>.63) return TEXT("Thick snow");
        if(Snow>.065) return TEXT("Snow flurries");
        if(Rain>.65) return TEXT("Heavy showers");
        if(Rain>.065) return TEXT("Light rain");
        if(Wind>69.) return TEXT("Breezy");
        return TEXT("Dry");
    }
};

inline FSky Read(const FDateTime& Day,double Hour)
{
    FSky F;
    F.Season=Season(Day);
    Hour=FMath::IsFinite(Hour)?FMath::Clamp(Hour,0.,23.999999):12.;
    F.Slot=FMath::FloorToInt(Hour*.5);
    const uint32 Date=uint32(Day.GetYear()*10000+Day.GetMonth()*100+Day.GetDay());
    auto Rand=[Date](int32 I,uint32 Stream)
    {
        return (Mix(Date*41u+uint32((I+12)%12)*197u+Stream*7717u)&65535u)/65535.;
    };
    const double P=F.Season==ETime::Summer?.21:F.Season==ETime::Spring?.36:
                   F.Season==ETime::Autumn?.42:.48;
    auto Front=[&](int32 Slot)
    {
        FSky A;
        Slot=(Slot+12)%12;
        const bool Festive=Day.GetMonth()==12 && Day.GetDay()>=21 && Day.GetDay()<=28;
        const bool Flurry=Festive && (Slot==5 || Slot==6 || Slot==9);
        const bool Showers=Flurry || Rand(Slot,0)<P;
        if(Showers)
        {
            const double Amount=.24+.76*Rand(Slot,1);
            if(F.Season==ETime::Winter && (Flurry || Rand(Slot,2)<.68))
                A.Snow=Flurry?FMath::Max(.55,Amount):Amount;
            else A.Rain=Amount;
        }
        A.Wind=24.+Rand(Slot,3)*(F.Season==ETime::Autumn?87.:56.);
        A.Bearing=Rand(Slot,4)*UE_DOUBLE_PI;
        return A;
    };
    const auto A=Front(F.Slot-1),B=Front(F.Slot);
    const double U=FMath::Clamp((Hour-2.*F.Slot)/.2,0.,1.);
    const double T=U*U*(3.-2.*U);
    F.Rain=FMath::Lerp(A.Rain,B.Rain,T);
    F.Snow=FMath::Lerp(A.Snow,B.Snow,T);
    F.Wind=FMath::Lerp(A.Wind,B.Wind,T);
    F.Bearing=A.Bearing+FMath::UnwindRadians(B.Bearing-A.Bearing)*T;
    return F;
}
}

