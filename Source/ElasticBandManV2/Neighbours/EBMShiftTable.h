#pragma once
#include "../Storybook/EBMStorybook.h"
#include "../Workshop/EBMOpeningHours.h"

namespace EBMNeighbours
{
using namespace EBMBook;
using namespace EBMJourney;
constexpr const TCHAR* Page=TEXT("friends");
struct FShift {int32 From,Until; EStation Place;};
struct FResident
{
    const TCHAR* Id;
    const TCHAR* Name;
    const TCHAR* Role;
    const TCHAR* Hello;
    const TCHAR* Help;
    const TCHAR* Thanks;
    int32 Pay;
    int32 Goal;
    FColor Colour;
    FShift Hours[3];
};
inline const FResident People[]={
    {TEXT("nell"),TEXT("Nell"),TEXT("Glass artist"),
     TEXT("I used to guide the little ferry. In the fog, a light in a window meant someone was waiting. Help me make one for your tent?"),
     TEXT("Try the rocks. Find a piece of glass or gather three stone. I only need to see the colour. Keep everything you find."),
     TEXT("The green in that stone is just like the old ferry lamp. Here, I cut a little window for you."),6,3,FColor(69,234,206),
     {{360,720,EStation::Bench},{720,1080,EStation::Shop},{1080,1380,EStation::Tent}}},
    {TEXT("tom"),TEXT("Tom"),TEXT("Mill mechanic"),
     TEXT("The old ferry lamp fell off its hook in a storm. Could you show me how you sort scrap into strong metal?"),
     TEXT("Gather two scrap metal. At the workbench, make Metal in Workshop. You keep the metal. I'll bend the hook."),
     TEXT("That's it! A hook with a little twist so the wind can't lift it out. You taught an old mechanic a new trick."),8,1,FColor(255,180,58),
     {{420,720,EStation::Mill},{720,1020,EStation::Bench},{1020,1260,EStation::Mill}}},
    {TEXT("rui"),TEXT("Rui"),TEXT("Night nurse"),
     TEXT("A girl and her dog got lost on the path back from the clinic. I want a lamp they can spot on the way home."),
     TEXT("Check the path from both ends. Stand by the clinic and the tent. Open my page there and mark the view."),
     TEXT("Two marks on our map. I can show the night team now. Take this little flame for the lamp."),6,3,FColor(255,141,188),
     {{1080,1440,EStation::Clinic},{0,420,EStation::Clinic},{420,660,EStation::Tent}}}
};
constexpr int32 Count=UE_ARRAY_COUNT(People);
inline EStation Station(int32 I,EBMLocalTime::FReading Time)
{
    if(I>=0 && I<Count) for(const FShift& S:People[I].Hours)
        if(Time.Open(S.From,S.Until)) return S.Place;
    return EStation::None;
}
inline FString Field(int32 I,const TCHAR* Key)
{
    return FString(People[I].Id)+TEXT(".")+Key;
}
}

