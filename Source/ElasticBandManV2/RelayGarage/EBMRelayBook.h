#pragma once
#include "EBMRelayGarage.h"
#include "../Meridian/EBMMeridianCity.h"
#include "../Storybook/EBMStorybook.h"
#include "../EBMWorld.h"

namespace EBMRelay
{
inline constexpr const TCHAR* Page=TEXT("relaygarage");
struct FModel
{
    bool Flight;
    const TCHAR* Name;
    const TCHAR* Key;
    const TCHAR* Title;
    const TCHAR* Coat;
    const TCHAR* Count;
    const TCHAR* Best;
    const TCHAR* Info;
    int32 Price;
    int32 Pay;
};
inline constexpr FModel Models[]={
    {false,TEXT("Swift"),TEXT("Swift key"),TEXT("swift"),TEXT("swiftcoat"),TEXT("local"),TEXT("roadtime"),
     TEXT("Follow five street stops, then return to Relay Works."),180,32},
    {true,TEXT("Skylark"),TEXT("Skylark key"),TEXT("skylark"),TEXT("skycoat"),TEXT("medical"),TEXT("airtime"),
     TEXT("Fly to four marked roofs, then land back at Relay Works."),325,54}
};
inline constexpr const TCHAR* Finishes[]={TEXT("Original"),TEXT("Lagoon"),TEXT("Orchid"),TEXT("Solstice")};
inline constexpr int32 Colours=int32(UE_ARRAY_COUNT(Finishes));
inline const FModel& Model(bool Air){return Models[Air?1:0];}
bool Enabled();
FString Award(AEBMCharacter& Hero,UEBMJourney& Run,bool Flight,double Seconds);
}
